# Arquitetura: estados, GUI externa (menu) e partes internas do editor

[Español](ARQUITECTURA_ESTADOS_GUI.md) · [English](ARQUITECTURA_ESTADOS_GUI.en.md) · **Português** · [Русский](ARQUITECTURA_ESTADOS_GUI.ru.md) · [Deutsch](ARQUITECTURA_ESTADOS_GUI.de.md) · [日本語](ARQUITECTURA_ESTADOS_GUI.ja.md)

Documento de análise e proposta de design para o branch `feature/estados-gui`.
Objetivo: **conectar as GUIs internas do editor entre si e com a GUI externa
(o menu inicial)**, de forma que um mesmo mecanismo (máquina de estados)
governe as duas superfícies. Baseia-se no que foi observado no código real, nas
boas práticas para projetos grandes e em padrões de editores consolidados
(pesquisados na internet, ver §3).

O documento descreve o design e o roteiro por fases. As **Fases 1, 2 e 3 já
estão implementadas** (orquestrador de estado da GUI, EditorEventBus e opções
do menu); a Fase 4 fica como plano. Cada fase entra em sua própria revisão em
`main`.

---

## 1. Estado atual (o que o código já resolve)

- `ApplicationStateMachine` (`src/States/ApplicationStateMachine.{h,cpp}`) já
  existe como fonte de verdade do alto nível: `MainMenu`, `Editing`,
  `Debugging`, `Playing`, `Exiting`. `Debugging` mantém a simulação editável;
  `Playing` representa o Jogo, que bloqueia a edição. Seu uso é um simples
  `transitionTo` + consulta `is`, sem submáquina nem eventos de transição.
- `main.cpp` é quem **decide o que é desenhado**, à mão: se o estado é
  `MainMenu`, desenha a fachada do pacote `MenusGUI` (menu MVP, `MenuModel`/
  `MenuView`/`MenuGUI`), e durante `Editing`, `Debugging` ou `Playing` mantém
  viva a fachada interna (`GUIManager` + `DockSpaceGUI`). E oculta os painéis,
  mas não suprime as janelas nem o DockSpace.
- A persistência das janelas internas já está resolvida e centralizada:
  `EditorConfig` (`estadoVentanas`) com `obtenerEstadosVentanas` /
  `restaurarEstadosVentanas`, além de aparência, câmera ativa, gizmo, idioma e
  sensibilidade. `GUIManager` é a fachada dessas janelas (seu pacote interno é
  `GUI/`).
- Elas já se comunicam "para dentro": o editor (opções → cena/grade/fundo;
  `editorConfig` → `GUIManager`), e "para fora": o menu (opções do menu →
  `EditorConfig.apariencia`/`idioma`/`sensibilidad`).
- Há um `EventBus` (`src/Events/EventBus.{h,cpp}`) com `subscribe`/
  `publish`/`unsubscribe` que hoje é usado para eventos de cena.

## 2. As duas lacunas a fechar

1. **`main` é a cola**: a transição menu↔editor e quais janelas são desenhadas
   são decididas em `main.cpp` (`ConsultarCierre`, `Escape`, `menuReflejado`).
   Esse conhecimento deveria viver na máquina de estados (ou num controlador
   que a use), não no laço da aplicação.
2. **As GUIs internas não conversam entre si de forma declarativa**: a janela
   de Estado e o overlay de carregamento já são independentes (apontado numa
   sessão anterior), mas o resto passa ponteiros / dados diretos (p. ex.
   "câmera ativa" se propaga de editor→previews, "aparência" de menu→editor)
   sem um canal comum. Ao crescer, isso volta a acoplar pacotes.

## 3. Opções pesquisadas (internet) e avaliação

### 3.1 A falácia de "um estado por janela"
O erro típico é transformar cada janela num estado da máquina (uma janela
aberta = um estado). Problemas: explosão de combinações, transições sem
significado e persistência difícil (como serializar "estado = {Inspetor
aberto, Estado fechado, ...}"?). A comunidade de editores ImGui (p. ex. o
segundo motor de referência, *gkNextEditor*: `EditorInterface` orquestra
painéis, `EditorUiState` guarda o que está visível) mostra o contrário: **a
visibilidade das janelas NÃO é estado, é configuração de interface**.

### 3.2 O padrão que se repete em todos os editores sérios (ImGui 1.91 e
editores de referência)
- Um **estado global de UI** (janela ativa / fachada visível) + um **estado de
  configuração por janela** (aberta/fechada, dock, tamanho). O ImGui 1.91
  introduz `GetStateStorage()` por janela/painel e esboça "panel state" para
  exatamente isso: estado por painel no `ImGuiContext`, alheio à lógica de
  negócio.
- Um **único ponto de entrada de render**: o estado da app determina qual
  fachada `main` invoca (menu vs editor), e dentro do editor cada painel é uma
  função/objeto que é desenhado se `EditorUiState` disser.
- **Mediator/EventBus** para que os pacotes não se conheçam por ponteiro: o
  editor de aparência não precisa saber quem é o gerenciador de cenas.

### 3.3 O que JÁ se encaixa no projeto (não é preciso reimplementar)
- `ApplicationStateMachine` = semente do orquestrador (estado de fachada).
- `GUIManager` = fachada das GUIs internas (já tem persistência de janelas).
- `MenusGUI` (MVP) = fachada externa já desacoplada pelo MVP.
- `EventBus` = canal de comunicação já existente.
- `EditorConfig` = fonte única de persistência.

## 4. Proposta: uma máquina de estados de GUI + um canal de eventos

### 4.1 Modelo (o que NÃO muda)
- `MainMenu`, `Editing`, `Debugging`, `Playing` e `Exiting` são estados da
  aplicação. A visibilidade das janelas continua sendo configuração de GUI,
  independente do modo de simulação.

### 4.2 Duas peças novas (pequenas, coerentes com o existente)

**A) `OrquestadorEstadoGUI` passa a ser o único que mexe na máquina e decide a
fachada de GUI por frame.** Fica no pacote `States` (puro: sem ImGui/GLFW, por
isso testável headless igual a `EditorConfig`). Tem a responsabilidade de:
- escutar eventos do menu (`manejarTeclaEscape` = "VoltarAoMenu" a partir do
  editor, `iniciarEstudio` = "Iniciar estúdio" a partir do menu inicial) por
  meio da API da fachada e do `ApplicationStateMachine`,
- refletir em `ApplicationStateMachine.transitionTo(...)`,
- expor `menuDebeEstarVisible()` / `escenaDebeCorrer()`, que `main` consulta no
  laço para desenhar.

**B) Um `EditorEventBus` interno** (reutiliza o `EventBus` existente, ou um bus
tipado desacoplado do `EditorConfig`) com mensagens declarativas:
- `VentanaEstadoCambio(open)` — a janela Estado atualiza sua própria
  visibilidade (já independente) e a publica.
- `AparienciaCambio(perfil)` — menu ↔ editor compartilham o perfil sem
  ponteiros.
- `CamaraActivaCambio(id)` — inspetor/previews ficam sabendo.
- `IdiomaCambio(locale)` — todos os rótulos se atualizam via um
  `onLanguageChanged`.
- `SensibilidadCambio(valor)` — o slider de Opções publica; main aplica à cena
  e persiste (substitui a leitura por frame).
- `ReiniciarConfiguracion` — "Restaurar configurações" publica; main reaplica
  os padrões gerais e do projeto, mantendo o nome do projeto.

O catálogo final fica em `EditorEventBus.h` (os do §4.2B + estes dois da
Fase 3; `VentanaActivaCambio` fica reservado para um `Settings` futuro).

Cada janela **assina o que precisa** e **publica o que produz**; nenhuma passa
um ponteiro para outra. É o padrão Mediator/Observer que o projeto já usa de
forma pontual, mas agora **declarado para todas as GUIs**.

### 4.3 Por que é a melhor opção para este projeto
- **Mínima mudança, máximo desacoplamento**: não mexe no motor, na cena nem na
  serialização. Apoia-se em fachadas e no `EventBus` que já existem.
- **Escalável**: adicionar um estado novo (p. ex. um `Settings` global) = um
  valor no enum + um ramo em `EditorController`; adicionar um painel =
  subscribe/publish.
- **Persistência sem ambiguidade**: o estado das janelas continua sendo um
  mapa de configuração (`EditorConfig.estadoVentanas`), não estados da FSM. A
  capacidade de restaurar a sessão (já implementada) fica intacta.
- **Testável**: `EditorController` e o bus são puros (sem ImGui), podem ser
  testados headless igual aos testes de `EditorConfig`.
- É o que fazem os editores grandes citados na pesquisa (estado global de UI +
  estado por janela + MessageBus), e coincide com a direção que o ImGui 1.91 já
  tomou (armazenamento de estado por janela).

## 5. Plano por fases (cada uma sem quebrar nada)

1. **Fase 0 (branch atual, já feita)**: branch `feature/estados-gui` sobre
   `master`, binding do menu e configuração em dia.
2. **Fase 1 — Orquestrador de estado da GUI (implementado em
   `feature/estados-gui`)**:
   - Classe pura **`OrquestadorEstadoGUI`** (pacote `src/States/`, headless, sem
     ImGui/GLFW) que centraliza as REGRAS que antes viviam soltas:
     - `manejarTeclaEscape()` — transição `Editing -> MainMenu` (antes ficava
       pendurada no callback de teclado de `main`); guarda: inofensiva se já
       estivermos no menu.
     - `iniciarEstudio()` — transição `MainMenu -> Editing` quando o menu pediu
       fechamento (`ConsultarCierre` da fachada); com consumo único da
       solicitação por frame (nova guarda _double-consume_).
     - `menuDebeEstarVisible()`, `escenaDebeCorrer()` — reflexos por frame que
       `main` consulta no laço; substituem os `appStateMachine.is(...)` soltos
       (a máquina já não vaza para o pacote `MenuGUI`).
   - `main` fica como intermediário de fachadas: pergunta ao `MenuGUI` pelo
     fechamento, chama o orquestrador (fonte de verdade da decisão) e reflete
     seu veredito em `SetMenuActivo(...)` com a mesma guarda de mudança que já
     tinha (evita tirar o usuário das subvistas a cada frame).
   - Verificação: compilar, `ctest` (testes headless do orquestrador junto com
     `configuracion-tests`), iniciar e testar menu→Iniciar estúdio→Escape→menu.
3. **Fase 2 — GUIs internas conectadas pelo `EditorEventBus` (implementada em
   `feature/gui-internas-bus`)**:
   - Definir as 4-5 mensagens-chave do §4.2B. Já estão em
     `src/Events/EditorEventBus.{h,cpp}`: `VentanaEstadoCambio`,
     `AparienciaCambio`, `CamaraActivaCambio`, `IdiomaCambio` e
     `VentanaActivaCambio` (reservado para um Settings futuro).
   - Migrar para o bus os vínculos diretos conhecidos:
     - `AparienciaCambio` — o menu (fachada `MenuGUI::setApariencia`) publica o
       perfil; main assina e aplica o estilo ImGui + fundo/grade da cena +
       persistência na hora (antes relia o perfil a cada frame). O estilo é
       aplicado a **toda** a paleta: o destaque é injetado em todos os papéis
       visuais e os cinzas azulados de fábrica do Dear ImGui (`FrameBg`,
       `Tab`/`TabDimmed`, `Border`/`Separator`, `TableHeaderBg`, `TextLink`,
       `DragDropTarget`) são derivados do destaque ou passam a cinza neutro;
       ver `GUI/Tema/TemaEditor.cpp` e `tema-tests`.
     - `IdiomaCambio` — o menu publica; main persiste na hora.
     - `CamaraActivaCambio` — "Usar esta câmera (navegação + vista)" na janela
       Câmeras publica o objeto; o GUIManager (dono do bus) seleciona o objeto
       para o inspetor (antes o GameScene chamava `EditorController`
       diretamente).
     - `VentanaEstadoCambio` — a janela Estado publica sua própria
       visibilidade (fechá-la com o "X" muda `stateGUI` sem que mais ninguém
       veja); main persiste em `estadoVentanas`.
   - O bus pertence ao `GUIManager` (`getEditorEventBus()`); menu, cena e main
     publicam/assinam sem se conhecerem.
   - Verificação: `eventbus-tests` (headless) + mudar aparência/idioma/
     câmera/janela ao vivo, persistir na hora, reiniciar e conferir que
     sobrevivem.
4. **Fase 3 — Polir as opções do menu (implementada em
   `feature/fase3-opciones-menu`)**:
   - **Observer no `MenuModel` (`Campo`/`setOnCampoCambio`)**: a fachada assina
     e traduz cada mutação do modelo num evento do bus
     (`MenuGUI::publicarCambio`). Fecha a lacuna da Fase 2: as vistas mudam o
     modelo diretamente, e agora isso também publica no bus (as mudanças da
     vista Opções chegam ao vivo à cena/persistência).
   - **`SensibilidadCambio`**: o slider publica e main aplica à cena + persiste
     na config geral; foi eliminado o polling por frame de
     `scene->setSensibilidadCamara(...)` no laço, e o valor é definido ao
     iniciar.
   - **Idioma com efeito ao vivo**: `MenuModel::traducir(clave)` (dicionário
     declarativo es/en) e os rótulos do menu são renderizados a partir do
     idioma atual (antes o seletor não mudava nada visível). *Atualizado:* hoje
     é `MenuModel::traducir(Texto::Nombre)` sobre `Localizacion/Textos.inc`
     (ver "Textos e idiomas" em `PROJECT_STRUCTURE.pt.md`).
   - **Reset de configuração**: botão "Restaurar configurações" em Opções →
     `restablecerConfiguracion()` (modelo) + `ReiniciarConfiguracion` (bus);
     main reaplica os padrões gerais e do projeto (`EditorConfig::restablecer`)
     mantendo o nome do projeto (não muda de pasta/cena).
   - As opções estão documentadas no `README.md` do pacote.
   - Verificação: `menu-tests` (tradução/reset/observer) + `eventbus-tests`
     (+Sensibilidad/Reiniciar) + `EditorConfigTests` (+`restablecer`); ctest
     10/10.
5. **Fase 4 — (futuro) estados superiores**: se for preciso ter
   `Settings`/`About` como telas, a mesma máquina + um overlay resolve, sem
   mexer nas fachadas.

## 6. Riscos e respostas

- **Risco: mexer demais em `main` desestabiliza a inicialização.** → A Fase 1
  mantém a mesma sequência de render frame a frame; apenas agrupa decisões.
- **Risco: muitos eventos = fluxo ilegível.** → Manter o catálogo de mensagens
  pequeno (os do §4.2B) e documentado; o bus é tipado, não um `std::any`
  livre.
- **Risco: perder a persistência das janelas.** → O `EditorConfig` é mantido
  como única fonte de estado das janelas; é proibido derivar a visibilidade da
  FSM.

## 7. Leituras / referências da pesquisa
- Dear ImGui 1.91: *per-window / per-viewport state storage*
  (`GetStateStorage`), direção oficial para o estado de painel.
- Editores de referência (padrão `EditorInterface` + `EditorUiState`, painéis
  como funções por meio de fachadas) — orientam a separação "visibilidade =
  config, não estado".
- Padrões clássicos: State, Mediator, Observer/EventBus, Fachada (GoF) — todos
  já presentes de forma parcial no projeto; a proposta os completa sem
  introduzir infraestrutura alheia.
