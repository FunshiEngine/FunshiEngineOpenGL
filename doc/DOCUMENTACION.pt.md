# Documentação técnica do editor

[Español](DOCUMENTACION.md) · [English](DOCUMENTACION.en.md) · **Português** · [Русский](DOCUMENTACION.ru.md) · [Deutsch](DOCUMENTACION.de.md) · [日本語](DOCUMENTACION.ja.md)

## 11. Estrutura de pastas MotorGrafico/

O motor organiza seus dados ao lado do executável (`{app}/MotorGrafico/`):

```
MotorGrafico/
├── Proyects/
│   └── <proyecto>/
│       ├── Memory/
│       │   ├── Binarios/Scene
│       │   ├── Interfaces/
│       │   ├── ConfiguracionProyecto.json
│       │   └── imgui.ini
│       └── src<proyecto>/
│           ├── modelos/
│           ├── Sonidos/
│           └── Scripts/
├── Configuraciones/
│   └── Configuracion.json        ← global (ultimo proyecto, idioma, las dos
│                                   sensibilidades y la apariencia: tema claro/oscuro,
│                                   modo blanco y negro, acento y fondo)
└── Exportaciones/
    └── <nombreExportacion>/
        ├── <Juego>.exe / <Juego>
        ├── Assets/                ← recursos del proyecto (en la raíz)
        ├── scenes/                ← escenas del juego
        │   ├── Scene.db
        │   └── SceneDir/
        ├── scripts/               ← fuentes de usuario (C++, Java)
        ├── cache/                 ← binarios compilados de scripts
        ├── include/               ← cabeceras del motor (scripts en runtime)
        ├── lib/                   ← deps runtime (.so Linux)
        └── JuegoExportado.json    ← metadatos del proyecto
```

Ao iniciar, `EditorConfig::asegurarEstructuraProyecto()` cria a estrutura e
migra automaticamente projetos antigos (diretamente sob `MotorGrafico/`) para
`MotorGrafico/Proyects/`, e a configuração global para `Configuraciones/`.

## 1. Como iniciar (sem terminal atrás da janela)

O executável NÃO precisa de um terminal: ao iniciar, redireciona toda a saída
de console (stdout/stderr, cout/cerr, printf) para um arquivo de log, assim
nenhum texto é despejado em console algum.

- **Duplo clique** no binário (ou abri-lo com o gerenciador de arquivos): sem
  terminal.
- **`./ejecutar.sh`** (só Linux): compila se for preciso e inicia o editor
  desacoplado (em segundo plano), escrevendo no log. No Windows não funciona
  (é um script bash que espera o binário `build/FunshiEngineGL` sem `.exe`); a
  via equivalente é iniciar `build\FunshiEngineGL.exe` como indicado abaixo.
- **Área de trabalho Linux** (`.desktop` em `~/.local/share/applications/`):

  ```
  [Desktop Entry]
  Name=FunshiEngineGL
  Exec=/ruta/a/FunshiEngineGL/build/FunshiEngineGL
  Type=Application
  ```

Só a inicialização **manual a partir de um terminal** (`./FunshiEngineGL`)
mantém esse terminal como pai do processo; mesmo assim a saída já vai para o
log e o terminal não mostra lixo.

### 1.1 Iniciar no Windows

O binário do Windows (`build\FunshiEngineGL.exe`, construído como app GUI, sem
console) é iniciado igual ao Linux, mas a **pasta de trabalho (`cwd`)
importa**: os assets relativos —em particular a pasta `Imagenes/` com os 36
ícones do explorador— são procurados primeiro ao lado do executável e depois
relativos ao `cwd`. Se nenhum caminho coincidir, o editor abre e funciona, mas
a grade de ícones fica vazia, e a única pista são as linhas `[IconosGUI]` do
log. Por isso:

```bat
cd FunshiEngineGL
build\FunshiEngineGL.exe
```

Iniciar com duplo clique a partir do Explorador equivale ao mesmo (o `cwd` é a
pasta do projeto). Não inicie o `.exe` a partir de outra pasta esperando que
ele "encontre sozinho" os assets: nesse caso, revise o log para confirmar onde
ele resolveu `Imagenes/`.

## 2. Logs

- Pasta: `logs/` **ao lado do executável** (é criada sozinha).
- Arquivo: `FunshiEngineGL_AAAAMMDD_HHMMSS.log` (um por inicialização, com
  carimbo de hora UTC), em modo append se já existia.
- Contém o diagnóstico de GPU, as mensagens `[diag]` do render e qualquer erro
  (`[MeshRenderer]`, `[IconosGUI]`, etc.).

No Windows o binário é construído como GUI (`WIN32_EXECUTABLE`): não abre
console; a saída também vai para o log.

## 3. Controles do editor

| Tecla | Ação |
|-------|--------|
| `E` | Alterna as interfaces do editor ON/OFF. Na navegação livre (OFF) o cursor fica fixo no centro e oculto |
| `Clique direito` mantido sobre a cena | Navegar/olhar a partir do editor com as interfaces visíveis (cursor capturado enquanto mantido; soltar o restaura) |
| `W` `A` `S` `D` | Frente / esquerda / trás / direita (diagonais permitidas e normalizadas) |
| `Espaço` / `Shift esq.` | Cima / baixo |
| `G` | Alterna o gizmo entre **Local** (eixos do objeto) e **Global** (eixos do mundo, não gira com o objeto) |
| `1` ou `T` | Gizmo: mover (Translate) |
| `2` ou `R` | Gizmo: girar (Rotate) |
| `3` ou `U` | Gizmo: escalar (Scale) |
| `X` `Y` `Z` | Guia de eixo do objeto selecionado (ver seção 4b) |
| `F5` / `F6` / `F7` | Simular / pausar-retomar / parar a simulação |
| `Ctrl+S` | Salvar o projeto a quente |
| `Ctrl+Z` / `Ctrl+Y` | Desfazer / refazer |
| `Escape` | Em play: vai para o jogo e não para a simulação (pare com `F7` ou com o painel de simulação). Na edição: voltar ao menu principal |

O modo do gizmo (Local/Global) também é escolhido no menu **"Gizmo"** da barra
superior do editor, e é persistido por projeto.

## 4. Configuração (persistida em JSON)

- **Sensibilidade do mouse-look (câmera)**: 0.15 por padrão. É ajustada em
  **Opções** do menu inicial (configuração geral).
- **Sensibilidade de movimento (WASD)**: 1.0 por padrão. É ajustada apenas em
  **Opções** do menu inicial (configuração geral).
- **Gizmo**: a operação (`gizmoOperacion`) e o sistema de coordenadas
  (`gizmoGlobal`) são salvos por projeto (seção `editor` de
  ConfiguracionProyecto.json).
- **Aparência** (`apariencia` de Configuracion.json, geral): tema claro/escuro
  (escuro por padrão), modo preto e branco, cor de destaque (RGB) e as cores do
  céu, que são duas: `fondoSuperior` (zênite) e `fondoInferior` (chão), com
  `radioDifuminado` como meia largura da transição ao redor do horizonte. O
  tema alcança toda a paleta do ImGui (`TemaEditor`) e o fundo e a cor efetiva
  da grade (`AparienciaUtil`).

## 4b. Grade, eixos e guia de eixo (viewport do editor)

- O objeto **"Grilla"** é criado pelo motor ao abrir a cena
  (`GameScene::asegurarGrilla`) se não existir, com o componente `Grid`. Só o
  primeiro objeto com esse componente é desenhado, e seu painel expõe apenas
  **Visível** e **Cor**: a grade é infinita e de densidade fixa (secundárias a
  cada `kSeparacionMenor` = 1 unidade, uma principal a cada `kMultiploMayor` =
  5). Os campos `tam`/`separacion` do componente continuam sendo serializados
  para que as cenas antigas sejam lidas igual, mas não são usados para
  desenhar.
- O raio desse círculo é escolhido pelo usuário (Opções -> Raio de
  esmaecimento, 20 a 600, 150 por padrão) e chega à cena em
  `Apariencia::radioDifuminado`. `Difuminado` (módulo de CPU puro) é quem o
  converte no trecho opaco e na curva: o início é derivado do raio em
  proporção constante (`kProporcionInicio` = 40/150) e o raio é limitado ali
  mesmo, então um valor corrompido na configuração não deixa a grade sem
  horizonte. A grade e a guia de eixo recebem o MESMO `Difuminado` (com
  subdivisões diferentes) e por isso sempre se desvanecem no mesmo
  círculo-horizonte.
- `GrillaRenderer` recorta a grade nesse círculo centrado na câmera: ele é ao
  mesmo tempo o horizonte e o limite de desenho. O esmaecimento é radial e por
  vértice (alpha por vértice, com `LineBuilder` interpolando entre as pontas):
  opacidade total até `dif.inicio` e queda quadrática até 0 em `dif.fin`. Um
  lote de linhas por largura (secundárias 1 px, principais 2 px, eixos 3 px) =
  3 draws por frame.
- Os três eixos (X vermelho, Y verde, Z azul) saem de `GuiaEje::colorEje`: uma
  só convenção para a grade, a guia de eixo e o gizmo. A grade e a guia ajustam
  essa cor por contraste contra o que têm por baixo
  (`AparienciaUtil::ejeContraste`): a cor efetiva da grade para a grade, e essa
  mesma cor (ou o fundo, se não houver grade visível) para a guia, de modo que
  no modo preto e branco o contraste é medido contra o branco ou o preto real.
  O ajuste escala o brilho, então com um eixo saturado pode não alcançar o
  mínimo de 0.35 de diferença de luminância.

- **Céu em degradê**: é desenhado como primeira passada (antes da grade e dos
  objetos) por meio de um fullscreen triangle e um shader que interpola entre
  `fondoSuperior` (zênite) e `fondoInferior` (chão) segundo a **direção de
  visão**, não segundo a posição do pixel: o fragment shader desprojeta o NDC
  no plano distante, subtrai a câmera e normaliza, de modo que o céu acompanha
  a câmera (ao olhar para cima, a cor superior ocupa mais tela mesmo que o
  pixel esteja na parte de baixo). As cores são resolvidas com
  `Cielo::coloresEfectivos`, que aplica
  a lógica P/B (ambas branco/preto segundo o tema) e o modo normal (respeita as
  cores escolhidas). A passada usa depth test ON + depth mask OFF para que o
  céu fique "atrás" de toda a geometria sem escrever profundidade. O triângulo
  é desenhado por `IRenderBackend::drawFullscreenTriangle` (o backend possui o
  VAO vazio que o core profile exige para qualquer desenho).
- **Skybox (cubemap de seis faces)**: se houver um componente `Skybox` visível
  com as 6 faces atribuídas, seu cubemap substitui o degradê. As faces são
  decodificadas e enviadas uma única vez por conjunto de caminhos e datas de
  modificação (`CacheCubemap::claveDeCaras` decide a invalidação) e a
  tentativa fracassada não se repete até que um arquivo mude; o aviso é uma
  vez por chave, não por frame.
- A guia de eixo (`X`/`Y`/`Z` sobre o objeto selecionado) reutiliza as mesmas
  constantes de esmaecimento (`SceneRenderer::dibujarGuiaEje` as lê de
  `GrillaRenderer`), com mais subdivisões (24) porque a reta é muito mais
  longa que uma linha da grade.

## 5. Movimento por máquina de estados (Input/EditorInput)

- Os callbacks GLFW (teclado/mouse) ficam em `src/Input/EditorInput.{h,cpp}`,
  fora de `main.cpp`.
- `onKey` APENAS registra o estado das teclas (PRESS/RELEASE). A cada frame o
  laço chama `EditorInput::aplicarMovimiento(dt)`, que combina as direções
  ativas num vetor `[direita, cima, frente]` e o normaliza: as diagonais
  (`W+A`, `W+D`, ...) se movem na mesma velocidade que um só eixo.
- O movimento só se aplica no estado **Editing** e quando o ImGui não captura
  o teclado (escrever num campo de texto não desloca a câmera).
- O pitch da câmera é limitado a +-89 graus (`kPitchMaxGrados` em
  `CameraComponent.cpp`) para que ela não "vire ao contrário".

## 6. GameObject "Scene" (raiz da cena)

Cada cena agora tem um objeto raiz chamado **"Scene"** (tipo `ObjetoEscena`,
derivado de `SimpleObject` sem geometria). Esse objeto é o pai estrutural de
**todas as entidades** da cena: objetos 3D, luzes, câmeras, etc. Ele é criado
automaticamente ao abrir ou criar uma cena (`SceneRegistry::createDefaultRoot`)
e é serializado como qualquer GameObject (id 0, sem malha). A hierarquia
visível no explorador/inspetor reflete essa estrutura: ao criar objetos sem
pai, eles ficam pendurados em "Scene". É compatível com cenas anteriores: ao
carregar um binário raiz antigo (salvo com malha), os bytes que sobram ficam
sem ler (EOF) e não quebram o formato.

## 7. Sistema de áudio (AudioEngine + AudioSource)

- **AudioEngine** (`src/Audio/`): motor de áudio concorrente com thread
  dedicada (`bucleAudio`). Recebe comandos por uma fila protegida com mutex
  (`reproducir`, `detener`, `detenerTodo`). Usa **MiniAudio** como backend; se
  não houver dispositivo de áudio ao iniciar, o motor fica em modo mudo (todas
  as chamadas retornam -1) sem quebrar nada.
- **AudioSource** (Component): anexado a um GameObject. Guarda o nome do clip
  (string, coincide com um arquivo em `Sonidos/` do projeto), volume (0-1),
  loop e reprodução automática. Ao entrar no modo **Play**
  (`GameScene::sincronizarAudioPlay`), a cena injeta o `AudioEngine` em cada
  `AudioSource` e dispara os de reprodução automática. Ao sair do play, para
  todos.
- **Inspetor**: o painel `SettingsAudioSource` permite editar clip, volume,
  loop, auto-play e testar reprodução/parada no editor.
- **Persistência**: é serializado length-prefixed (string + floats + bools)
  junto ao GameObject; compatível com cenas antigas (campos novos leem
  0/false no final).

## 8. Criador de Interfaces (CreadorDeInterfaces)

Janela do editor (acessível pelo menu **Janelas > Criador UI**) para criar
assets de UI em `Memory/Interfaces/<nome>.json` do projeto atual. Funções:

- **Lista de interfaces**: mostra todas as do projeto; clique para carregar na
  área de edição.
- **Edição de widgets**: 5 tipos — Rótulo, Botão, Checkbox, Slider,
  EntradaTexto. Cada widget pode ter um **Som** (dropdown com clips de
  `Sonidos/`).
- **Salvar**: escreve o JSON no disco.
- **Ativar no canvas**: a interface do rascunho se torna a "ativa" e se reflete
  no `CanvasInterface` (janela acoplável para testar).
- **Uso no jogo**: ver seção 9 (InterfaceComponent).

Formato JSON: nome, título, largura/altura (px), array de widgets (tipo,
rótulo, valores, som). O `CanvasInterface` pinta ao vivo o estado de
checkbox/slider/texto.

## 9. InterfaceComponent (UI do jogador / HUD)

O componente `InterfaceComponent` é anexado a QUALQUER GameObject. Tem um
campo: **Nome da interface** (asset em `Memory/Interfaces/`). Ao entrar no
**modo Play** (`start == true`), `GameScene::GUI` procura o primeiro objeto com
`InterfaceComponent` cujo nome não esteja vazio, chama
`CreadorDeInterfaces::activarInterfaz(nombre)` (carrega o JSON se não estiver
ativo) e passa essa `UserInterfaceCustom` ao `CanvasInterface`. Como o canvas
no modo play é um **overlay em tela cheia** (`setModoPlay(true)`), a interface
é desenhada **diretamente na frente da câmera principal** (HUD do jogo).

O estado editável (checkbox, slider, texto) é mantido entre frames enquanto a
mesma interface continuar ativa (a instância `interfazActiva_` do criador
persiste).

Para adicionar: clique direito no inspetor > **Adicionar Interface** > edite o
nome do asset.

## 10. Exportar jogo (distribuição standalone)

No editor: menu **Arquivo > Exportar jogo** (barra superior). Abre um diálogo
modal com a configuração:

| Campo | Descrição |
|---|---|
| **Nome do executável** | Nome do binário final (sem extensão). |
| **Nome do projeto exportado** | Nome da pasta sob `MotorGrafico/Exportaciones/`. |
| **Plataforma de destino** | Linux (nativo) ou Windows (cross-compile MinGW). |

Ao pressionar **Exportar**, o motor executa numa thread separada (não bloqueia
o editor, spinner indeterminado no diálogo):

1. Gera um projeto CMake temporário com `BUILD_RUNTIME=ON`: a raiz do engine
   constrói **apenas sua biblioteca** (sem executável do editor nem testes) e
   `FUNSHI_JAVA=ON` inclui suporte a scripts Java via JNI (os scripts `.java`
   do projeto viajam e são executados em tempo de execução).
2. Compila a biblioteca e o executável do jogo. O binário usa um ponto de
   entrada dedicado (`main_juego.cpp`) que **NÃO inclui código do editor**
   (GUIManager, MenuGUI, painéis): apenas o runtime do jogo (cena, física,
   scripts, render, input). Ao iniciar, lê `JuegoExportado.json` ao seu lado e
   entra direto no modo jogo. O ImGui é inicializado para o runtime (contexto
   básico), sem a infraestrutura de GUI do editor.
3. Empacota em `MotorGrafico/Exportaciones/<nome>/` com estrutura
   **simplificada** (sem replicar a hierarquia do editor):
   - Executável (`<nome>.exe` no Windows, `<nome>` no Linux).
   - `Assets/` diretamente na raiz (modelos, texturas, etc. do projeto).
   - `scenes/` com a cena do projeto (`Scene.db` e `SceneDir/`).
   - `scripts/` com os fontes do usuário (C++ e Java).
   - `cache/` com binários compilados de scripts (se existirem).
   - `include/` com os cabeçalhos do motor que `BackendCpp` usa ao compilar os
     scripts C++ na primeira execução.
   - `lib/` com as `.so` do sistema no Linux (Bullet, miniaudio, GLFW); no
     Windows as DLL vão ao lado do `.exe`, que é onde o loader as procura.
   - `JuegoExportado.json` com os metadados do projeto.
   
   **NÃO são incluídos** arquivos do editor: `Memory/Interfaces/`,
   `ConfiguracionProyecto.json`, `imgui.ini` nem a estrutura
   `MotorGrafico/Proyects/`.

Enquanto a exportação roda, o diálogo **não pode ser fechado** (nem com o X nem
com Fechar); ao terminar, fica aberto mostrando o resultado até que o usuário o
feche.

**Scripts C++ do jogo exportado:** os fontes viajam com o projeto e
`BackendCpp` os compila na **primeira execução** na máquina que roda o jogo,
com a classe que a cena declara. É preciso um compilador C++ nessa máquina
(`g++`/`cl` no PATH ou a variável `FUNSHI_CXX`); os cabeçalhos do motor estão
em `include/`. As execuções seguintes reutilizam o artefato já compilado.

**Requisitos para o cross-compile Windows:** toolchain MinGW
(`x86_64-w64-mingw32-g++`, `x86_64-w64-mingw32-gcc`, `windres`) e as
dependências do motor (GLFW, Bullet, Assimp, ncurses) construídas para MinGW e
alcançáveis por `find_package`. O exportador escreve o toolchain
(`toolchain-mingw.cmake`) e o passa ao configure com
`-DCMAKE_TOOLCHAIN_FILE`.

**Iniciar o jogo exportado:**
```bash
# Linux
./MotorGrafico/Exportaciones/MiJuego/MiJuego

# Windows
MotorGrafico\Exportaciones\MiJuego\MiJuego.exe
```

O binário exportado inicia direto no modo jogo (duplo clique, sem argumentos).
Num binário do motor também valem as flags de sempre: `--proyecto <nome>` abre
o projeto no modo editor e `--juego` força o modo jogo sem manifesto.
