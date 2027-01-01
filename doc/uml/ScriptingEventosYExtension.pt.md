# Scripting, Eventos, Threads, Mods, Rede e WebUI — FunshiEngineOpenGL

[Español](ScriptingEventosYExtension.md) · [English](ScriptingEventosYExtension.en.md) · **Português** · [Русский](ScriptingEventosYExtension.ru.md) · [Deutsch](ScriptingEventosYExtension.de.md) · [日本語](ScriptingEventosYExtension.ja.md)

Documentação técnica passo a passo do runtime de scripts multilíngue (C++, Java, Kotlin, Rust), do contrato ABI `v0.0.45`, da reflexão, dos eventos globais, de `DatosPartida`, do sistema de threads, dos mods nativos `.fmod`, do subsistema de rede UDP e da engine `WebUI`.

---

## 1. Arquitetura de `ScriptRuntime` e Contrato ABI (`Behaviour/`)

Localização: `src/Behaviour/{IScriptBehaviour,ComportamientoCargado}.h`, `src/Behaviour/{ScriptRuntime,ScriptGameObject*,ManifiestoScriptsPrecompilados}.{h,cpp}`, `src/Objetos/Componentes/Scripting/Script.*`.

```mermaid
flowchart TD
    COMP["Componente Script<br/>dllPath, nameClass, valores_, comportamiento_"]
    RT["ScriptRuntime (despachante estático)<br/>Mapeamento por extensão: .cpp/.java/.kt/.rs<br/>Proprietario de TareasScript e hooks alSoltarScript"]
    ABI["Tabelas POD C-ABI (append-only)<br/>versionApiTexto = '0.0.45' (versionRuntimeScript = 45)<br/>ApiScriptGameObject (version = 19)<br/>ScriptServices (version = 32)<br/>GuardiaHiloScript (SOLO_HILO_PRINCIPAL)"]
    MAN["ManifiestoScriptsPrecompilados<br/>scripts_bin/manifiesto.json (valida runtimeVersion)"]

    subgraph BACKENDS ["Implementacoes BackendScript"]
        BCPP["BackendCpp + CacheArtefactosCpp (fnv1a64 + #include transitivos)"]
        BJAVA["BackendJava + ResolucionJdk + JVM/JNI + Cargador child-first"]
        BKOT["BackendKotlin (kotlinc + FunshiSdk.kt sobre JVM compartilhada)"]
        BRUS["BackendRust (rustc rlib + cdylib, ABI Rust v1, JSON fields)"]
    end

    COMP --> RT
    RT --> ABI
    RT --> MAN
    RT --> BACKENDS
```

### Contratos ABI, afinidade de thread e mutações diferidas
- **Versionamento**: `versionApiMayor = 0`, `versionApiMenor = 0`, `versionApiParche = 45` (`versionRuntimeScript = mayor*10000 + menor*100 + parche = 45`). Incluído em todas as chaves de cache e em `ManifiestoScriptsPrecompilados`.
- **`ApiScriptGameObject` (v19)**: nome, transform local/global, console (thread-safe), `RigidBody` (velocidade horizontal/linear/angular, salto, impulsos, torque, massa, gravidade, atrito, freeze, ativo), `EmisorParticulas`, `Animador2D`/`SpriteRenderer`, `Material`/`Materiales` (difuso, emissão, opacidade, modo de transparência + limiar de recorte alfa, `uvOffset`, `uvScale`, shader personalizado `.frag`/`.vert`), `AnimadorTransform`, `AnimadorEsqueletico` (root motion, ossos ocultos, sombras, transform de osso), `SocketHueso`, `CameraComponent` (FOV, near/FOV em primeiro plano), `Model` (camada de desenho, bounds locais, leitura e edição de vértices dinâmicos em runtime), `Terreno` (altura, normal, buraco, camada dominante), máquina de estados de animação (`animSetBool/Int/Float`, `animTrigger`, `animEstadoActual`).
- **`ScriptServices` (v32)**: áudio SFX (com barramento, volume e atenuação por handle), música, consultas de objetos (`objetoPorNombre/Id/Etiqueta`, `objetosPorNombre/Etiqueta` sem limite), teclado/mouse/gamepad/`MapaAccionesJuego`, gravidade global, mutações diferidas (`crearObjeto`, `destruirObjeto`, `clonarObjeto`, `agregarCollider*`, `agregarRigidBody`, `instanciarPrefab`), raycast com camadas e ignorados, WebUI, UI nativa (botões, sliders, caixas de seleção, menus suspensos), `InterfazGrafica`, rede UDP e `RedScripts`, troca de cena e `DatosPartida` (incluindo salvamento em pasta portável de usuário síncrono e assíncrono), `EventosScript`, `TareasScript`, `EfectosPantalla`, perfis de qualidade, `NavGrid2D` (`navHornear`, `navBuscarCamino`), `Ventana` (resolução, tela cheia, VSync), escala de tempo (`fijarEscalaTiempo`, `deltaTimeSinEscala`), `EstadoPantallaCarga` e `cerrarJuego`.
- **Guarda de thread (`GuardiaHiloScript`)**: envolve quase todas as entradas de `ApiScriptGameObject` e `ScriptServices`, exceto `imprimirConsola` e as funções `tarea*`/`esHiloPrincipal`; chamadas fora da thread principal são registradas uma vez e retornam valores neutros.
- **Mutações diferidas**: criações, clonagens em RAM (`std::stringstream` em `ClonadorObjetos`), instanciação de prefabs (`Prefab::deserializarNodos`), componentes e remoções de objetos são enfileirados em `altasPendientes_`, `componentesPendientes_` e `bajasPendientes_` e aplicados ao concluir a iteração de `GameScene::update` (`procesarPeticionesObjetos()`).

---

## 2. Reflexão e Serialização de Campos (`Behaviour/Reflection/`)

Localização: `src/Behaviour/Reflection/BehaviourReflection.{h,cpp}`, `BehaviourReflectionValores.cpp`.

- **17 tipos (`TagTipo`)**: `Entero`, `Flotante`, `Doble`, `Booleano`, `Texto`, `Vec3`, suas 6 variantes de array (`Enteros..Vec3s`), `Grupo`, `Grupos`, `Objeto`, `Objetos` e `Componente`.
- **Macros C++**: `REFLECT_INICIO(CLASE)`, `REFLECT_CAMPO(M)`, `REFLECT_RANGO(M, MIN, MAX)`, `REFLECT_ARRAY(M)`, `REFLECT_COMPONENTE(M, TIPO)`, `REFLECT_GRUPO(M)`, `REFLECT_GRUPOS(M)`, `REFLECT_FIN`.
- **Serialização e alinhamento**: `guardarValoresCampos` / `cargarValoresCampos` validam todos os comprimentos e a profundidade com `LimitesSerializacion`. Ao recarregar um script, `alinearValores()` emparelha valores anteriores por nome com os `DefCampo` atuais, aplica coerção segura entre escalares numéricos ou `Texto -> Objeto`, e restaura o valor padrão quando o tipo muda. As referências `Objeto` e `Componente` são persistidas pelo nome do dono e resolvidas por meio de ganchos injetados por `GameScene`.

---

## 3. Fluxo Passo a Passo dos 4 Backends de Scripting

### 3.1 `BackendCpp` e Cache Transitivo de `#include` (`CacheArtefactosCpp.h`)

```mermaid
flowchart TD
    S1["1. Android? -> dlopen direto libfunshi_script_&lt;stem&gt;.so a partir de nativeLibraryDir"]
    S2["2. Desktop: ManifiestoScriptsPrecompilados::buscarArtefacto('cpp', versionRuntimeScript)<br/>Se existir: reutiliza handle em modulosPrecompilados sem compilar"]
    S3["3. Chave de cache (CacheArtefactosCpp):<br/>hashBase = hex64(fnv1a64Texto(canonical(fuente) | compilador | flags | runtime=versionRuntimeScript))<br/>version = huellaVersionFuenteMemo(fuente, dirsInclude)<br/>(uma impressão digital por fonte em cada passo de CompiladorScriptsEscena, com SesionHuellas)<br/>(fnv1a64 recursivo do .cpp + todos os #include locais/SDK, profundidade máx. 32, máx. 256 arquivos)"]
    S4["4. Mutex por artefato lockCompilacion(ruta):<br/>Se artefactoDisponible + sidecars (.strict_ok/.warnings) atendem opções -> pular compilação"]
    S5["5. Compilar em tmp_&lt;id&gt;/modulo.&lt;ext&gt; via Proceso::ejecutar / ejecutarConBloque(vcvars64 UTF-16)<br/>GCC/Clang: -std=c++17 -shared -fPIC -O2 -fno-gnu-unique<br/>MSVC: /LD /std:c++17 /O2 /MD[d] /EHsc /EXPORT:FUNSHI_CREAR_COMPORTAMIENTO"]
    S6["6. Renomear atomicamente para &lt;tmp&gt;/funshi_scripts/script_&lt;hashBase&gt;_&lt;version&gt;.&lt;ext&gt;"]
    S7["7. Carregamento dinâmico (mtxCargaDinamica): dlopen(RTLD_NOW|RTLD_LOCAL) / LoadLibraryA<br/>Resolver FUNSHI_CREAR_COMPORTAMIENTO -> conectarApi + servicios -> camposReflejados()<br/>registrarCarga(): incrementa refcount e limpa artefatos obsoletos sem referencias"]
    S8["8. Descarregamento seguro:<br/>soltarScript() (cancela/aguarda TareasScript + limpa inscricoes) -> onStop -> delete instancia<br/>-> destruir ComportamientoCargado (std::function de DefCampo) -> dlclose/FreeLibrary -> registrarDescarga()"]

    S1 --> S2 --> S3 --> S4 --> S5 --> S6 --> S7 --> S8
```

- **Critério de recompilação**: depende apenas do arquivo. `BackendCpp::tieneArtefactoVigente()` e o passo 4 de `compilarYCargar()` verificam que exista um artefato não vazio (`artefactoDisponible()`) no caminho `script_<hashBase>_<version>` ou um artefato pré-compilado em `ManifiestoScriptsPrecompilados`. Como `version` é a impressão digital do conteúdo da fonte e dos seus `#include`, uma fonte modificada produz outro caminho e é compilada em um artefato novo sem reescrever o existente.

### 3.2 `BackendJava`, `BackendKotlin` e `BackendRust`

| Backend | Detecção de toolchain | Compilação e cache | Carregamento e reflexão |
|---|---|---|---|
| **`BackendJava`** (`FUNSHI_JAVA`) | `ResolucionJdk`: emparelha `libjvm` e `javac` a partir da **mesma raiz JDK** (`FUNSHI_LIBJVM`, `<exe>/jre`, `Toolchains/jdk`, `JAVA_HOME`, registro/sistema) | Compila o SDK embutido (`Comportamiento`, `Nativo`, `Cargador`, `Red`, `Escena`, `Partida`, `Eventos*`) em `<tmp>/funshi_scripts/java/runtime_<ver>/clases` | `JNI_CreateJavaVM` (ou `adoptarJvmExterna` no Android ART), `RegisterNatives` (223 métodos em `Nativo`, `BackendJavaRegistro.cpp`), `Cargador` (subclasse anônima de `ClassLoader`, child-first: `findClass` lê o `.class` de `clasesDir` e o define com `defineClass`, e `loadClass` delega ao pai as classes do SDK e da biblioteca padrão, e as que não estão em `clasesDir`; em cache por `clasesDir + clase + mtime` da fonte), reflexão via `Class.getFields()` |
| **`BackendKotlin`** (`FUNSHI_JAVA`) | `ResolucionKotlin`: localiza `kotlinc` e `kotlin-stdlib.jar` (`FUNSHI_KOTLINC`, `Toolchains/kotlin`, `KOTLIN_HOME`, PATH) | Compila `FunshiSdk.kt` após o SDK Java e depois o `.kt` com `kotlinc -cp <clasesDir> -d <clasesDir>` | Compartilha JVM e `Cargador` via `BackendJava`; reflexão inclui campos privados não sintéticos (`Class.getDeclaredFields()`, exclui `static` e `$`) |
| **`BackendRust`** | `ResolucionRust`: `FUNSHI_RUSTC`, `CARGO_HOME/bin`, `~/.cargo/bin`, `PATH` | Compila `SdkRustEmbebido` (`kVersionAbiRust = 1`) uma vez para `libfunshi_sdk.rlib` e cada `.rs` para `cdylib` (`--extern funshi_sdk=...`) | `FUNSHI_DLOPEN`, valida `funshi_rs_version_abi() == 1`, resolve `funshi_rs_{crear,destruir,iniciar,activar,desactivar,actualizar,detener,contacto,campos_json,inyectar_json}` |

- **Resolução de ferramentas em tempo de execução**: os caminhos que o CMake incorpora na compilação são usados apenas como último recurso, depois do override por variável de ambiente e das localizações da máquina. O compilador C++ (`compilador()` em `BackendCpp.cpp`, exposto por `BackendCpp::compiladorRuta()`) aplica `CompilacionCpp::elegirCompilador()`: `FUNSHI_CXX`; depois `FUNSHI_CXX_COMPILER` incorporado se existir em disco; depois `cl` se `vcvars64EnRaices(raicesVisualStudio())` encontrar um toolset do Visual Studio, ou `g++`. `RutaCabecerasScript::resolver()` aceita `FUNSHI_SRC_DIR` ou o valor incorporado apenas se existir como caminho absoluto, relativo ao diretório de trabalho ou relativo ao executável (`include` no pacote instalado). `ResolucionJdk::conBibliotecaHorneada()` deriva a raiz do JDK da biblioteca JVM incorporada apenas se o arquivo existir e nenhuma raiz tiver sido encontrada antes no sistema.

---

## 4. Eventos Globais, `DatosPartida` e `Hilos` / `TareasScript`

Localização: `src/Behaviour/{EventosScript,AvisosEscenaScript,DatosPartida}.{h,cpp}`, `src/Hilos/{HiloActual,MotorHilos,TareasScript}.{h,cpp}`.

```mermaid
sequenceDiagram
    participant SCR as "Script (C++/Java/Kotlin/Rust)"
    participant EV as "EventosScript::global()"
    participant TS as "TareasScript (2 workers)"
    participant DP as "DatosPartida"
    participant GS as "GameScene::update (Thread Principal)"

    SCR->>EV: suscribir / alColisionInicio / alPasoFijo (dono = TareasScript::duenoActual())
    Note over EV: Eventos reservados da engine:<br/>ColisionInicio, ColisionPersistencia, ColisionFin,<br/>EscenaCargada, EscenaDescargada, PasoFijo<br/>Despacho FIFO por snapshot · limite de recursão 16

    SCR->>TS: enSegundoPlano(trabajo, alTerminar) / despues(seg, fn)
    TS->>TS: worker executa trabajo() com g_canceladaActual
    GS->>TS: procesar(dtJuego) na thread principal
    TS->>SCR: dispara alTerminar / Despues / HiloPrincipal sob DuenoEnCurso

    SCR->>DP: partidaGuardarEnUsuarioAsincrono(archivo)
    Note over DP: Serializa JSON na thread principal -> escrita atômica (.tmp + rename)<br/>em MotorHilos::compartido() -> notifica na thread principal via TareasScript

    Note over GS,TS: Ao parar ou recarregar script: ScriptRuntime::soltarScript(instancia)<br/>1. tareas.detenerDe(instancia) aguarda workers em curso e executa liberar()<br/>2. Cancela inscricoes em EventosScript, AvisosEscenaScript, DatosPartida e RedScripts
```

---

## 5. Sistema de Mods Nativos (`.fmod`) (`Mods/`)

Localização: `src/Mods/Api/{ApiMod.h,RegistroPanelesMods.*,ServiciosMods.*,DatosEscenaMods.*}`, `src/Mods/Formato/{ModVersion.*,ManifiestoMod.*,LectorZip.*}`, `src/Mods/Carga/{CargaDinamica.h,GestorMods.*,CargadorMods.*}`.

```mermaid
flowchart TD
    M1["1. GestorMods::descubrir(pastas Motor e Proyecto)<br/>Varre *.fmod ordenados por caminho"]
    M2["2. LectorZip::leerEntrada('ManifiestoMod.json') -> ManifiestoMod::parsear()<br/>esquemaVersion==1, id='Autor.Nombre', versao semver, tipo='nativo', puntoEntrada"]
    M3["3. Validacoes de conjunto:<br/>- Rejeita todas as duplicatas de id<br/>- Valida versionMotor (RangoVersion) contra FUNSHI_VERSION_STR<br/>- Rejeita conflitos declarados<br/>- Ponto fixo de dependencias obrigatorias e versionMin"]
    M4["4. Ordenação topológica determinística de Kahn<br/>(Antes/requerida: dep -> mod; Despues: mod -> dep; empates por id alfabético)<br/>Nos restantes rejeitados como ciclos"]
    M5["5. CargadorMods::cargar():<br/>Extrai para cache/mods/&lt;id&gt; se mudar selo (.funshi_sello = size:mtime:entry)<br/>LectorZip::extraerTodo() aplica anti-zip-slip em 2 passagens (caminhos + canonical prefix)"]
    M6["6. FUNSHI_DLOPEN + dlsym('funshi_mod_api')<br/>Valida 0 &lt; versionApi &lt;= versionApiMod (2) e version no offset 0 de ApiModServicios"]
    M7["7. fijarModEnEjecucion(id) -> IMod::init(tablaServicios()) -> limpiarModEnEjecucion()<br/>Se IMod::dibujar != nullptr registra painel 'Mod:&lt;id&gt;:__propio' em RegistroPanelesMods"]
    M8["8. Descarregamento em ordem inversa: remover paineis -> IMod::shutdown() -> FUNSHI_DLOPENCERRAR"]

    M1 --> M2 --> M3 --> M4 --> M5 --> M6 --> M7 --> M8
```

---

## 6. Subsistema de Rede UDP e `RedScripts` (`Red/`)

Localização: `src/Red/{SocketUdp,ProtocoloRed,SesionRed,RedScripts}.{h,cpp}`.

```mermaid
sequenceDiagram
    participant CLI as "Cliente (RedScripts + SesionRed)"
    participant SRV as "Servidor (SesionRed + RedScripts)"

    Note over CLI,SRV: ProtocoloRed v3: Magic 'FNSH' (0x464E5348), cabeçalho 14B, payload máx. 1180B (total 1194B)
    CLI->>SRV: 1. HandshakeReq (version=3, idJuego)
    SRV-->>CLI: 2. Desafio (token SipHash-2-4 sem estado, vinculado a IP/porta e janela de 10s)
    CLI->>SRV: 3. Respuesta (version, idJuego, desafio)
    SRV-->>CLI: 4. HandshakeAck (atribui peerId, máx. 16 clientes, token de desconexão 64-bit)

    Note over CLI,SRV: Camada de aplicação RedScripts (canal bit 1)
    SRV-->>CLI: 5. kBienvenida (u64 nonce)
    CLI->>SRV: 6. kEntrada (SipHash-2-4(clave, nonce) + ate 256B datosEntrada)
    Note over SRV: Valida chave + disparo síncrono AvisoRed::PedirEntrada (expira em 6s -> SinEntrada)
    SRV-->>CLI: 7. kAceptado -> dispara ConectarJugador

    Note over CLI,SRV: Dados: NoConfiable (<=1100B), Confiable e EnOrden (<=64KB em blocos de 1100B)<br/>Retransmissão 0.14s · Ping 1.5s · Timeout 8s · EWMA RTT (0.875/0.125) e perda<br/>Troca de cena: SRV envia kEscena -> CLI responde kEscenaLista -> EscenaListaEnTodos<br/>DNS de hostnames executa em thread separada, mensagens retidas (máx. 4096) durante pausa ou carregamento
```

---

## 7. Engine Embutida `WebUI` (`WebUI/`)

Localização: `src/WebUI/{IWebUIBackend.h,VistaWebUI.h,BackendNull.h,WebUIRuntime.*,BackendCef.*,BackendAndroidWebView.*,VistasWebUI.*,EstadoInterfaces.*,ColocacionInterfaz.*}`.

```mermaid
sequenceDiagram
    participant MAIN as "MainArranque.cpp (editor) / main_juego.cpp (jogo exportado)"
    participant RT as "WebUIRuntime"
    participant CEF as "BackendCefWebUI (C++20 pimpl)"
    participant VIS as "VistasWebUI + EstadoInterfaces"
    participant GPU as "OpenGL3Backend"

    MAIN->>RT: 1. ejecutarSubproceso(argc, argv) (primeiro passo da inicialização, antes de log, janela e GL)
    RT->>CEF: CefExecuteProcess() -> se >= 0 encerra como subprocesso Chromium
    MAIN->>RT: 2. inicializar(argc, argv) (editor: em prepararArranque(), antes da janela · jogo exportado: após criar o contexto GL)
    RT->>CEF: CefInitialize (windowless_rendering=true, external_message_pump=true)

    loop Cada quadro na thread principal
        MAIN->>RT: 3. bombear() -> CefDoMessageLoopWork()
        MAIN->>VIS: 4. sincronizar(interfaces, ...)
        Note over VIS: Cria novas visões, recarrega se mudar caminho ou mtime HTML,<br/>envia EstadoInterfaces (JSON Pointer RFC 6901) via ExecuteJavaScript(FunshiUI.actualizar)
        VIS->>CEF: actualizar() -> le console.log('__funshi_salida__' + JSON) -> EstadoInterfaces::definirSalida
        VIS->>CEF: render(vista)
        CEF->>GPU: Se OnPaint marcou frameNuevo: swizzle BGRA->RGBA8 -> updateTexture2D()
    end

    MAIN->>RT: 5. descarregar visoes -> apagar() -> CefShutdown() (antes de destruir ImGui/GL)
```

- **Recursos do CEF**: no build do editor (`CMakeLists.txt`, `POST_BUILD`), `libcef.so`/`libcef.dll`, `icudtl.dat`, `resources.pak`, `chrome_100_percent.pak`, `chrome_200_percent.pak` e `locales/` são copiados para o diretório do executável, de modo que a biblioteca do CEF e os seus recursos compartilham pasta. `GameExporter` (`copiarRuntimeCef()`) copia esse conjunto, mais `v8_context_snapshot.bin`, `snapshot_blob.bin` e as bibliotecas de EGL/GLES/SwiftShader presentes, da pasta do editor para a saída do jogo exportado.
- **Fallback e Android**: sem `FUNSHI_CEF` ou diante de falha em `CefInitialize`, `WebUIRuntime` alterna automaticamente para `BackendNullWebUI` (`"null"`). No Android, `BackendAndroidWebView` (`"android_webview"`) delega ao `WebView` nativo de `MainActivity.kt` e recebe saída JS via `registrarSalidaDesdeJni()`.
