# Architecture: states, outer GUI (menu) and editor internals

[Español](ARQUITECTURA_ESTADOS_GUI.md) · **English** · [Português](ARQUITECTURA_ESTADOS_GUI.pt.md) · [Русский](ARQUITECTURA_ESTADOS_GUI.ru.md) · [Deutsch](ARQUITECTURA_ESTADOS_GUI.de.md) · [日本語](ARQUITECTURA_ESTADOS_GUI.ja.md)

Analysis and design proposal for the `feature/estados-gui` branch.
Goal: **connect the editor's internal GUIs with each other and with the outer
GUI (the start menu)**, so that a single mechanism (a state machine) governs
both surfaces. It is based on what was observed in the actual code, on good
practices for large projects and on patterns from established editors
(researched online, see §3).

The document describes the design and the roadmap by phases. **Phases 1, 2 and
3 are already implemented** (GUI state orchestrator, EditorEventBus and menu
options); Phase 4 remains a plan. Each phase lands in its own revision on
`main`.

---

## 1. Current state (what the code already solves)

- `ApplicationStateMachine` (`src/States/ApplicationStateMachine.{h,cpp}`)
  already exists as the high-level source of truth: `MainMenu`, `Editing`,
  `Debugging`, `Playing`, `Exiting`. `Debugging` keeps the simulation editable;
  `Playing` represents Game, which blocks editing. Its use is a simple
  `transitionTo` + an `is` query, with no sub-machine or transition events.
- `main.cpp` is what **decides what gets drawn**, by hand: if the state is
  `MainMenu` it draws the facade of the `MenusGUI` package (MVP menu,
  `MenuModel`/`MenuView`/`MenuGUI`), and during `Editing`, `Debugging` or
  `Playing` it keeps the internal facade alive (`GUIManager` +
  `DockSpaceGUI`). E hides the panels, but does not suppress the windows or the
  DockSpace.
- Persistence of the internal windows is already solved and centralized:
  `EditorConfig` (`estadoVentanas`) with `obtenerEstadosVentanas` /
  `restaurarEstadosVentanas`, plus appearance, active camera, gizmo, language
  and sensitivity. `GUIManager` is the facade of those windows (its internal
  package is `GUI/`).
- They already communicate "inwards": the editor (options → scene/grid/
  background; `editorConfig` → `GUIManager`), and "outwards": the menu (menu
  options → `EditorConfig.apariencia`/`idioma`/`sensibilidad`).
- There is an `EventBus` (`src/Events/EventBus.{h,cpp}`) with `subscribe`/
  `publish`/`unsubscribe`, used today for scene events.

## 2. The two gaps to close

1. **`main` is the glue**: the menu↔editor transition and which windows are
   drawn are decided in `main.cpp` (`ConsultarCierre`, `Escape`,
   `menuReflejado`). That knowledge should live in the state machine (or in a
   controller that uses it), not in the application loop.
2. **The internal GUIs do not talk to each other declaratively**: the Status
   window and the loading overlay are already independent (pointed out in a
   previous session), but the rest pass pointers / data directly (e.g. "active
   camera" is propagated editor→previews, "appearance" menu→editor) without a
   common channel. As it grows, this couples packages again.

## 3. Options researched (online) and evaluation

### 3.1 The "one state per window" fallacy
The typical mistake is to turn each window into a state of the machine (an open
window = a state). Problems: an explosion of combinations, meaningless
transitions, and hard persistence (how do you serialize "state = {Inspector
open, Status closed, ...}"?). The community of ImGui editors (e.g. the second
reference engine, *gkNextEditor*: `EditorInterface` orchestrates panels,
`EditorUiState` stores what is visible) shows the opposite: **window visibility
is NOT a state, it is interface configuration**.

### 3.2 The pattern that repeats in every serious editor (ImGui 1.91 and
reference editors)
- A **global UI state** (active window / visible facade) + a **per-window
  configuration state** (open/closed, dock, size). ImGui 1.91 introduces
  `GetStateStorage()` per window/panel and outlines "panel state" for exactly
  this: per-panel state in `ImGuiContext`, separate from business logic.
- A **single render entry point**: the app state determines which facade
  `main` invokes (menu vs editor), and inside the editor each panel is a
  function/object that is drawn if `EditorUiState` says so.
- **Mediator/EventBus** so packages do not know each other by pointer: the
  appearance editor does not need to know who the scene manager is.

### 3.3 What ALREADY fits the project (no need to re-implement)
- `ApplicationStateMachine` = seed of the orchestrator (facade state).
- `GUIManager` = facade of the internal GUIs (already has window
  persistence).
- `MenusGUI` (MVP) = outer facade, already decoupled through MVP.
- `EventBus` = already existing communication channel.
- `EditorConfig` = single source of persistence.

## 4. Proposal: a GUI state machine + an event channel

### 4.1 Model (what does NOT change)
- `MainMenu`, `Editing`, `Debugging`, `Playing` and `Exiting` are application
  states. Window visibility remains GUI configuration, independent of the
  simulation mode.

### 4.2 Two new pieces (small, consistent with what exists)

**A) `OrquestadorEstadoGUI` becomes the only one that touches the machine and
decides the GUI facade per frame.** It lives in the `States` package (pure: no
ImGui/GLFW, so it can be tested headless just like `EditorConfig`). It is
responsible for:
- listening to menu events (`manejarTeclaEscape` = "BackToMenu" from the
  editor, `iniciarEstudio` = "Start studio" from the start menu) through the
  facade's API and the `ApplicationStateMachine`,
- reflecting them in `ApplicationStateMachine.transitionTo(...)`,
- exposing `menuDebeEstarVisible()` / `escenaDebeCorrer()`, which `main` queries
  in the loop to draw.

**B) An internal `EditorEventBus`** (reusing the existing `EventBus`, or a typed
`EditorConfig`-detached bus) with declarative messages:
- `VentanaEstadoCambio(open)` — the Status window updates its own visibility
  (already independent) and publishes it.
- `AparienciaCambio(perfil)` — menu ↔ editor share the profile without
  pointers.
- `CamaraActivaCambio(id)` — inspector/previews find out.
- `IdiomaCambio(locale)` — all labels refresh through an `onLanguageChanged`.
- `SensibilidadCambio(valor)` — the Options slider publishes; main applies it
  to the scene and persists it (replaces the per-frame read).
- `ReiniciarConfiguracion` — "Reset configuration" publishes; main reapplies the
  general and project defaults, keeping the project name.

The final catalog lives in `EditorEventBus.h` (the ones in §4.2B + these two
from Phase 3; `VentanaActivaCambio` stays reserved for a future `Settings`).

Each window **subscribes to what it needs** and **publishes what it produces**;
none passes a pointer to another. It is the Mediator/Observer pattern the
project already uses here and there, but now **declared for all GUIs**.

### 4.3 Why it is the best option for this project
- **Minimal change, maximum decoupling**: it does not touch the engine, the
  scene or serialization. It relies on facades and on the `EventBus` that
  already exist.
- **Scalable**: adding a new state (e.g. a global `Settings`) = one value in the
  enum + one branch in `EditorController`; adding a panel = subscribe/publish.
- **Unambiguous persistence**: the window state remains a configuration map
  (`EditorConfig.estadoVentanas`), not FSM states. The ability to restore the
  session (already implemented) stays intact.
- **Testable**: `EditorController` and the bus are pure (no ImGui), they can be
  tested headless just like the `EditorConfig` tests.
- It is what the large editors referenced in the research do (global UI state +
  per-window state + MessageBus), and it matches the direction ImGui 1.91
  already took (state storage per window).

## 5. Plan by phases (each one without breaking anything)

1. **Phase 0 (current branch, already done)**: `feature/estados-gui` branch on
   top of `master`, menu binding and configuration up to date.
2. **Phase 1 — GUI state orchestrator (implemented in `feature/estados-gui`)**:
   - Pure class **`OrquestadorEstadoGUI`** (package `src/States/`, headless, no
     ImGui/GLFW) that centralizes the RULES that used to live scattered:
     - `manejarTeclaEscape()` — `Editing -> MainMenu` transition (it used to hang
       off `main`'s keyboard callback); guard: harmless if we are already in
       the menu.
     - `iniciarEstudio()` — `MainMenu -> Editing` transition when the menu asked
       to close (the facade's `ConsultarCierre`); the request is consumed only
       once per frame (new _double-consume_ guard).
     - `menuDebeEstarVisible()`, `escenaDebeCorrer()` — per-frame reflections
       that `main` queries in the loop; they replace the scattered
       `appStateMachine.is(...)` calls (the machine no longer leaks into the
       `MenuGUI` package).
   - `main` becomes a go-between for facades: it asks `MenuGUI` about closing,
     calls the orchestrator (source of truth for the decision) and reflects its
     verdict in `SetMenuActivo(...)` with the same change guard it already had
     (it avoids pulling the user out of the sub-views every frame).
   - Verification: build, `ctest` (headless tests of the orchestrator together
     with `configuracion-tests`), start and test menu→Start studio→Escape→menu.
3. **Phase 2 — Internal GUIs connected through `EditorEventBus` (implemented in
   `feature/gui-internas-bus`)**:
   - Define the 4-5 key messages of §4.2B. They are already in
     `src/Events/EditorEventBus.{h,cpp}`: `VentanaEstadoCambio`,
     `AparienciaCambio`, `CamaraActivaCambio`, `IdiomaCambio` and
     `VentanaActivaCambio` (reserved for a future Settings).
   - Migrate known direct links to the bus:
     - `AparienciaCambio` — the menu (facade `MenuGUI::setApariencia`) publishes
       the profile; main subscribes and applies the ImGui style + the scene's
       background/grid + persistence instantly (it used to re-read the profile
       every frame). The style is applied to the **whole** palette: the accent
       is injected into every visual role and Dear ImGui's stock bluish grays
       (`FrameBg`, `Tab`/`TabDimmed`, `Border`/`Separator`, `TableHeaderBg`,
       `TextLink`, `DragDropTarget`) are derived from the accent or become a
       neutral gray; see `GUI/Tema/TemaEditor.cpp` and `tema-tests`.
     - `IdiomaCambio` — the menu publishes; main persists instantly.
     - `CamaraActivaCambio` — "Use this camera (navigation + view)" in the
       Cameras window publishes the object; GUIManager (owner of the bus)
       selects the object for the inspector (GameScene used to call
       `EditorController` directly).
     - `VentanaEstadoCambio` — the Status window publishes its own visibility
       (closing it with "X" changes `stateGUI` without anyone else seeing it);
       main persists it in `estadoVentanas`.
   - The bus is owned by `GUIManager` (`getEditorEventBus()`); menu, scene and
     main publish/subscribe without knowing each other.
   - Verification: `eventbus-tests` (headless) + change appearance/language/
     camera/window live, persist instantly, restart and check that they
     survive.
4. **Phase 3 — Polish the menu options (implemented in
   `feature/fase3-opciones-menu`)**:
   - **Observer in `MenuModel` (`Campo`/`setOnCampoCambio`)**: the facade
     subscribes and translates each model mutation into a bus event
     (`MenuGUI::publicarCambio`). It closes the Phase 2 gap: the views mutate
     the model directly, and now that also publishes on the bus (changes from
     the Options view reach the scene/persistence live).
   - **`SensibilidadCambio`**: the slider publishes and main applies it to the
     scene + persists it in the general config; the per-frame polling of
     `scene->setSensibilidadCamara(...)` in the loop was removed and it is set
     at startup.
   - **Language with live effect**: `MenuModel::traducir(clave)` (declarative
     es/en dictionary) and the menu labels are rendered from the current
     language (before, the selector changed nothing visible). *Updated:* today
     it is `MenuModel::traducir(Texto::Nombre)` on top of
     `Localizacion/Textos.inc` (see "Texts and languages" in
     `PROJECT_STRUCTURE.en.md`).
   - **Configuration reset**: "Reset configuration" button in Options →
     `restablecerConfiguracion()` (model) + `ReiniciarConfiguracion` (bus);
     main reapplies the general and project defaults
     (`EditorConfig::restablecer`) keeping the project name (it does not change
     folder/scene).
   - The options are documented in the package's `README.md`.
   - Verification: `menu-tests` (translation/reset/observer) +
     `eventbus-tests` (+Sensibilidad/Reiniciar) + `EditorConfigTests`
     (+`restablecer`); ctest 10/10.
5. **Phase 4 — (future) higher states**: if `Settings`/`About` are needed as
   screens, the same machine + an overlay handles it, without touching the
   facades.

## 6. Risks and answers

- **Risk: touching `main` too much destabilizes startup.** → Phase 1 keeps the
  same frame-by-frame render sequence; it only groups decisions.
- **Risk: many events = unreadable flow.** → Keep the message catalog small
  (the ones in §4.2B) and documented; the bus is typed, not a free
  `std::any`.
- **Risk: losing window persistence.** → `EditorConfig` is kept as the single
  source of window state; deriving visibility from the FSM is forbidden.

## 7. Readings / research references
- Dear ImGui 1.91: *per-window / per-viewport state storage*
  (`GetStateStorage`), the official direction for panel state.
- Reference editors (`EditorInterface` + `EditorUiState` pattern, panels as
  functions through facades) — they guide the "visibility = config, not state"
  separation.
- Classic patterns: State, Mediator, Observer/EventBus, Facade (GoF) — all
  already partially present in the project; the proposal completes them
  without introducing foreign infrastructure.
