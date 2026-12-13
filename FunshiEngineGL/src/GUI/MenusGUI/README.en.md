# MenuGUI package — Engine start interface (menu)

[Español](README.md) · **English** · [Português](README.pt.md) · [Русский](README.ru.md) · [Deutsch](README.de.md) · [日本語](README.ja.md)

Package that modularizes the engine's start menu with a solid architecture
following good software design practices: **separation of concerns** (SRP),
**low coupling** between layers, **high cohesion** within each class,
**dependency inversion** (DIP) and **open/closed** (OCP) to add screens
without rewriting logic.

> Originally it only reorganized the previous menu; **Phase 3** added real
> functionality to the package: live label translation, change observer
> (published to the bus) and configuration reset. The model is still pure and
> testable (no ImGui/GLFW).

## Package files

| File | Layer | Responsibility (SRP) |
|---|---|---|
| `MenuModel.h` | **Model / pure logic** | State and navigation between views + configuration data (project name, language). **No ImGui or GLFW** → testable and reusable. |
| `MenuView.h/.cpp` | **View / presentation** | ImGui drawing. It only reads the model and delegates actions back (MVP). It makes no decisions and owns no domain data. |
| `StartMenuPresenter.h` | **Presenter / bridge** | Turns the model into "menu open/closed" for the rest of the engine and syncs external changes back. It does not draw. |
| `MenuGUI.h/.cpp` | **Facade** | Assembles the package and exposes the stable public interface. The rest of the engine only talks to it. |
| `README.md` | Documentation | This file: architecture, rules and extension guide. |

## Architecture and dependency direction (only one)

```
                 main.cpp (solo ve la fachada)
                        │  ConsultarMenu / SetMenuActivo
                        ▼
   ┌────────────── MenuGUI (fachada) ──────────────┐
   │  StartMenuPresenter ──► MenuModel ◄── MenuView│
   │  (puente motor)         (lógica)   (ImGui)    │
   └───────────────────────────────────────────────┘
```

- `MenuGUI` → `StartMenuPresenter` → `MenuModel` ← `MenuView`.
- The model **does not know** the view exists (dependency inversion: logic
  does not depend on the UI).
- The view **does not know** main exists (it only knows the model through a pointer).
- main **does not know** the package's internal classes (the facade encapsulates them).

## `MenuModel` contract

```cpp
enum class Vista { Principal, Opciones, ConfigProyecto, Ninguna };

void mostrarMenu();        // abre el menú (Vista::Principal)
void iniciarEstudio();     // cierra el menú (Vista::Ninguna)
void abrirOpciones();
void abrirConfigProyecto();
void volver();             // de Opciones/ConfigProyecto → Principal

bool estaVisible() const noexcept;
Vista getVista() const noexcept;
// datos: nombreProyecto (get/set), idioma (get/set), idiomas (get),
// sensibilidadCamara (get/set, multiplicador del mouse look en Opciones),
// traducir(Texto::Nombre) (texto de Localizacion/Textos.inc en el idioma activo),
// setOnCampoCambio(observer) y restablecerConfiguracion() (reset de opciones)
```

All transitions are trivial assignments of the `vista` enum.

## Screens (behavior preserved)

| View | Content |
|---|---|
| `Principal` | Centered card: logo, name and version; **Current project** box (name, 2D/3D type and last modification date, or a hint when no project is chosen) with the "Start studio" button (disabled without a project); "Configure project", "Options" and "Exit" rows with icon and description. |
| `Opciones` | "Options" title, **General** box with the language and segmented tabs (Audio, Appearance, Controls, Shortcuts, Projects); each tab is a box that reaches the bottom. "Back" centered at the bottom. |
| `ConfigProyecto` | On the left, a "Configure project" box with Create project, Projects (with the count) and Import project, and "Back" at the bottom. On the right, the chosen section: 2D/3D cards and the **Project details** box (name and "Create project" button, no popup), the project list (double click enters; right click renames or deletes) or the import. |
| `Ninguna` | Menu hidden → the editor runs (same as "Start studio"). |

## Menu options (Options view) — live effect and persistence

| Option | Immediate effect | Persistence | Channel / test |
|---|---|---|---|
| **Language** (`setIdioma`) | Menu labels are translated instantly (`MenuModel::traducir`) | **General** config on change (`guardarGeneral`) | `IdiomaCambio`; `menu-tests` (translation) |
| **Camera sensitivity** (`setSensibilidadCamara`) | Applied to the scene when the slider is released (mouse look) | **General** config on change | `SensibilidadCambio`; `eventbus-tests` |
| **Appearance** | Full ImGui style (theme, RGB accent in every role, factory bluish grays to neutral gray), viewport background and grid instantly | **General** config on change | `AparienciaCambio`; `eventbus-tests` and `tema-tests` (accent coverage) |
| **Reset appearance** | Returns the profile to factory values | **General** config | `AparienciaCambio` event with the default profile; `menu-tests` |
| **Reset configuration** | Returns language/sensitivity/appearance to factory + project state (windows, gizmo, camera) | General + project instantly | `ReiniciarConfiguracion`; `menu-tests` (reset) and `EditorConfigTests` (`restablecer`) |

Flow rules:
- Every model mutation (view or facade) notifies `MenuModel::Campo`;
  the facade turns the field into a bus event (`MenuGUI::publicarCambio`) and
  **main** applies it to the scene and persists it. The view does not know the bus.
- The **project name** is kept on reset: it defines the folder/project
  (`src<Name>` + `Memory`) and a reset must not switch projects.
- Texts: none is written in the views; they come from `Localizacion/Textos.inc`
  (one block per language, position `numeroIdioma * N + texto`). The combo's
  language list comes from there too. See "Texts and languages" in
  `doc/PROJECT_STRUCTURE.en.md`.
- Persistence: `apariencia`, `idioma` (code `es`/`en`/...), `sensibilidadCamara` live in the
  **general** config; `estadoVentanas`, `gizmoOperacion`, `camaraActivaId` in the
  **project** config (see `EditorConfig`).

## Integration with `main.cpp`

`main` no longer looks at internal states of GUI classes: it only talks to the
`MenuGUI` facade.

```cpp
MenuGUI menu(window);          // ensamblado por inyección de la ventana

// en el bucle principal:
const bool menuAbierto = menu.ConsultarMenu();
if (menuAbierto) {
    menu.SetMenuActivo(true);
    menu.ConsultarCierre();    // "Iniciar Estudio" → cierra (consumo único)
} else {
    menu.SetMenuActivo(false); // mantiene el modelo en Ninguna
}
```

The state machine (`src/States/ApplicationStateMachine.h`, `MainMenu`/
`Editing`) remains available as the **source of truth** for the transition;
the facade only reports the menu state.

## Extension rules (guide for the future)

1. **New screen**: (a) new value in `MenuModel::Vista`, (b) transition method
   in the model, (c) new case in the `switch` of `MenuView::contentGUI`
   + render method. OCP: existing logic is not rewritten.
2. **New data source** (e.g. project path): property in
   `MenuModel` + accessors + sync from `StartMenuPresenter`
   (never from the view).
3. **`MenuModel` must stay free of ImGui/GLFW** — that is what keeps the
   logic testable and the UI replaceable.
4. The view may assume ImGui (it is its responsibility), but it must not import
   engine headers outside the package.
5. External changes to the menu state (open/close, data) come in through
   `MenuGUI` (facade), never by mutating the internal classes directly.
