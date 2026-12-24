<!--
    FunshiEngineGL - Motor de juegos 3D con OpenGL e ImGui
    Copyright 2026 Gianfranco Ivan Enrique

    SPDX-License-Identifier: Apache-2.0
-->

# FunshiEngineGL user manual

[Español](MANUAL_DE_USO.md) · **English** · [Português](MANUAL_DE_USO.pt.md) · [Русский](MANUAL_DE_USO.ru.md) · [Deutsch](MANUAL_DE_USO.de.md) · [日本語](MANUAL_DE_USO.ja.md)

Practical guide for editor users: how to build a scene, assign assets by
dragging them and write scripts with the exact API the engine exposes.

> Related documentation: [README.en.md](../README.en.md) (features and
> building), [PROJECT_STRUCTURE.en.md](PROJECT_STRUCTURE.en.md) (architecture),
> [CAMARAS_VISTAS_PREVIAS.en.md](CAMARAS_VISTAS_PREVIAS.en.md) (cameras) and
> [DOCUMENTACION.en.md](DOCUMENTACION.en.md) (internal architecture
> notes).

## Contents

1. [Requirements and quick start](#1-requirements-and-quick-start)
2. [Projects and folder structure](#2-projects-and-folder-structure)
3. [Editor tour](#3-editor-tour)
4. [Objects and components](#4-objects-and-components)
5. [Undo / redo of editor operations](#5-undo--redo-of-editor-operations)
6. [Assets by drag & drop](#6-assets-by-drag--drop)
7. [Physics](#7-physics)
8. [Audio](#8-audio)
9. [Game interfaces (HUD)](#9-game-interfaces-hud)
10. [Cameras](#10-cameras)
11. [Saving and opening scenes](#11-saving-and-opening-scenes)
12. [Editor appearance and settings](#12-editor-appearance-and-settings)
13. [Scripts: concepts and life cycle](#13-scripts-concepts-and-life-cycle)
14. [C++ scripting: full reference](#14-c-scripting-full-reference)
15. [Java scripting (JNI)](#15-java-scripting-jni)
16. [Hot reload and debugging](#16-hot-reload-and-debugging)

17. [Built-in terminal](#17-built-in-terminal)
18. [Editor mods (.fmod)](#18-editor-mods-fmod)
19. [Scene inspection API](#19-scene-inspection-api)
20. [Particles and effects](#20-particles-and-effects)
21. [Native game interface (Canvas)](#21-native-game-interface-canvas)
22. [Screen effects](#22-screen-effects)

---

## 1. Requirements and quick start

**Dependencies:** CMake >= 3.16, a C++17 compiler, OpenGL 3.3 core (no GLU),
GLFW, GLM, Assimp and Bullet. Java is optional (only for Java scripting): if the
build finds a JDK, `FUNSHI_JAVA=ON` support is compiled automatically.

The **core profile is mandatory**: the engine requests an OpenGL 3.3 core
context (GLFW `GLFW_OPENGL_CORE_PROFILE` + `GLFW_OPENGL_FORWARD_COMPAT`) because
all its rendering uses shaders and no fixed-function state. If the GPU does not
support it, startup stops with a console message and the window does not open;
in that case update the driver. The actual requirement is GLSL 330, which is
what the engine's shaders need.

```bash
cmake -S FunshiEngineGL -B FunshiEngineGL/build
cmake --build FunshiEngineGL/build -j$(nproc)
./FunshiEngineGL/build/FunshiEngineGL
```

**First steps:**

1. The start menu shows the **Current project** box with the chosen project
   (name, 2D or 3D type and last modification date) and the **Start studio**
   button. **Options** sets the language, audio, appearance, controls and
   shortcuts. Open **Configure project**: the box on the left has **Create
   project**, **Projects** and **Import project**. To create one, pick the 2D
   or 3D card and type its name in the **Project details** box; the **Create
   project** button creates it with its folders. In **Projects** pick one with
   a click (a double click goes straight to the editor). Right-clicking a
   project opens **Edit name**: type the new name and the modal confirms it,
   renaming the folder right away. The same context menu offers **Delete
   project**: the modal asks for confirmation and deletes the scene, assets
   and settings of that project from disk (irreversible). If you delete the
   open project, the engine goes back to the "no project" state.
2. Move around the scene with `W`/`A`/`S`/`D`, `Space`/`Shift` and the mouse (FPS navigation).
   `E` hides the panels; `Escape` returns to the menu while editing. In Debug or
   Game, `Escape` belongs to the game (for example, to open its pause menu) and
   does not end the simulation: end it with the button on the simulation panel,
   at the very top, or with `F7`. `E` does not hide that panel. If the game has
   captured the cursor, `Ctrl` + right click releases it so you can reach the
   buttons; a click on the game gives it back.

---

## 2. Projects and folder structure

When a project is created, the engine generates the structure under
`{app}/FunshiEngine-DATA/Proyects/<project>/`:

> **Where the data lives.** `{app}` is the executable's folder when the
> engine is in a folder it can write to: the development build and also the
> Windows installation, which is per user
> (`%LOCALAPPDATA%\Programs\FunshiEngineGL`, without asking for administrator
> rights). If the engine is in a folder it cannot write to —a copy in
> `Program Files`, a read-only mounted folder, the engine started as
> administrator—, it uses
> `%APPDATA%\FunshiEngineGL\FunshiEngine-DATA` (Windows) or
> `$XDG_DATA_HOME/FunshiEngineGL/FunshiEngine-DATA`, falling back to
> `~/.local/share/FunshiEngineGL/FunshiEngine-DATA` (Linux and macOS) instead. The
> effective path is printed to the console at startup, and the migration of the
> previous folder, if there was anything, is reported in the status bar. Migrated
> projects keep working: asset paths are stored relative to the project, not
> as absolute paths.
>
> **The CLI uses the same folder.** On startup the editor records its data
> folder in `ubicacion-motor.json`, inside the per-user data folder
> (`%APPDATA%\FunshiEngineGL` on Windows, `~/.local/share/FunshiEngineGL` on
> Linux). FunshiCLI uses it unless another one is configured (`projectsDataDir`
> or `FUNSHI_DATA_DIR`), so projects created with the CLI show up in the
> editor. An exported game does not record it.
>
> The startup log (`logs/FunshiEngineGL_<YYYYMMDD_HHMMSS>.log`, see the tree)
> also lives in that data folder, so it is written even when the engine is in
> a folder it cannot write to. If that folder is not writable either, the engine
> falls back to the system temporary folder
> (`%TEMP%\FunshiEngineGL\logs` or `/tmp/FunshiEngineGL/logs`), and only if all three
> options fail does it run without a log file and write to the console.

```
FunshiEngine-DATA/
├── logs/
│   └── FunshiEngineGL_<AAAAMMDD_HHMMSS>.log   ← log de arranque (UTC), uno por ejecucion
├── Proyects/
│   └── <proyecto>/
│       ├── <proyecto>.fnep           ← archivo del proyecto: doble clic lo abre
│       ├── Memory/
│       │   ├── Binarios/Scene        ← escenas binarias
│       │   ├── ConfiguracionProyecto.json
│       │   ├── Rendimiento.json          ← performance switches (optional)
│       │   └── imgui.ini
│       ├── Mods/                     ← mods del proyecto (.fmod, ver seccion 18)
│       └── src<proyecto>/            ← assets del proyecto (raiz del explorador)
│           ├── modelos/              ← .obj/.fbx que arrastra el editor
│           ├── Sonidos/              ← clips de audio (.wav/.mp3/...)
│           └── Scripts/              ← scripts del usuario (.cpp/.java)
# ├── Mods/                             ← mods globales del motor (.fmod, ver seccion 18)
├── Configuraciones/
│   └── Configuracion.json            ← configuracion global (ultimo proyecto, idioma,
│                                       sensibilidades y apariencia: tema, B/N, acento,
│                                       fondo y radio de difuminado)
└── Exportaciones/
    └── <nombreExportacion>/          ← juegos exportados (ver seccion 10.1)
        ├── <Juego>.exe / <Juego>     ← ejecutable standalone
        ├── Assets/                   ← recursos del proyecto (modelos, texturas, etc.)
        ├── scenes/                   ← escenas del juego
        │   ├── Scene.db
        │   └── SceneDir/
        ├── scripts/                  ← fuentes de usuario (C++, Java)
        ├── cache/                    ← binarios compilados de scripts
        ├── include/                  ← cabeceras del motor (para scripts en runtime)
        ├── lib/                      ← dependencias runtime (.so Linux)
        └── JuegoExportado.json       ← metadatos del proyecto
```

**Project file (`.fnep`).** Every project has a `<project>.fnep` inside its
folder. Opening it (double click, or `FunshiEngineGL path/to/project.fnep`)
starts the editor directly in that project, skipping the menu. The editor
creates it together with the project, renames it with the project and, at
startup, generates it for projects that do not have one yet. It is a small JSON
(`formato`, `version`, `nombre`, `motor`); a `.fnep` copied outside its
project's folder does not open (the editor reports it in the log and starts in
the menu).

**Importing a project.** **Configure project → Import project** brings in a
project that lives somewhere else (for example, copied from another computer or
from a USB drive):

1. Press **Choose folder...** and pick the project folder, or **Choose .fnep
   file...** and pick its `.fnep`.
2. The editor checks that it is a project (it has `Memory/` and `src<Name>/`) and
   suggests its name. If a project with that name already exists, type another one.
3. Press **Import**: the project is **copied** into the projects folder
   (`Proyects/`); the original is not modified. With a different name,
   `src<Name>` and the `.fnep` are renamed.
4. The project shows up in **Projects**; open it from there like any other.

If the copy fails (full disk, permissions) nothing is left half done: the copy
is made first in a hidden folder and only takes its final name when it finishes.

Associating the extension with the editor:

- **Windows**: the installer does it.
- **Linux**: run `packaging/instalar_asociacion_linux.sh <installation folder>`
  once (it installs the launcher and the MIME type for the current user).


In the tree, folders marked with `#` are created by the engine (you do not have
to create them by hand). The engine creates its global `Mods/` folder and, when
a project is created, `Memory/` and `src<project>/`: asset folders (`Sonidos/`,
`Scripts/`, the project's `Mods/`) are created by the user, from the file
browser, wherever they are needed. No asset depends on a specific folder: the
engine stores the file's **path**, so the file can be in any folder inside
`src<project>/`. The editor's file tree lists the **project root**
(`src<name>`).

> **Packaging note:** in the Windows installer the browser points at the
> project root; old development builds (Linux) could point at the scripts
> folder. If a dropdown or drag & drop shows up empty, check which root your
> tree is listing.

**File operations.** In the **grid** of the selected folder (right click on an
item) the context menu offers "Rename", "Delete file" or "Delete folder" (as
appropriate); in the **tree**, the same menu appears on the folder (plus "New
folder"), and renaming asks for the name in a **dialog** with the field ready
for typing: `Enter` confirms and `Escape` (or **Cancel**) discards. Both panels
use the same dialog. Deleting asks for confirmation in a dialog and
**cannot be undone**: deleting a folder also removes all its contents, and the
tree and the grid refresh right away. **Undo/redo**
(`Ctrl+Z` / `Ctrl+Y`) does not cover deleted files.

**Scene paths.** The meshes, textures, script sources and audio files used by
the scene are stored **relative** to the `src<project>/` folder. That is why,
when a project is renamed (start menu) or its whole folder is moved, scenes
keep loading without touching anything: the `src<name>` root moves together
with the project. Inside the file browser, when a file or folder is
**renamed** or **moved**, the engine immediately rewrites the scene references
that pointed to that path and saves the modified scene. Limitations:
a **copy** (dragging with `Ctrl`) is not tracked, because neither path changes;
changes made **outside** the engine (Windows Explorer, a terminal, an `mv`)
only refresh the file tree, they rewrite nothing, so in that case you do have
to drag the asset into its inspector again.
If a reference points to a file that no longer exists, when the **scene is
opened** the engine searches for that file by name inside the project folder:
with **exactly one match** it repairs the reference, writes it to the log
(`[escena] ruta reparada: ...`) and saves the scene; with **several** or
**none** it does not guess and leaves the path as it was, and then you do have
to drag the asset into its inspector again (the script inspector also warns
`El fuente del script no existe` with the path it looked for).

**Asset manifest (`SceneAssets.json`).** Next to the scene binaries the engine
keeps `Memory/Binarios/SceneAssets.json`, a readable add-on that gathers the
asset paths of every object (mesh, the material's 4 textures and the script
dll). It does not replace the `.db`: it is regenerated on **every** save and,
when loading, its paths take **precedence** over those in the `.db` (old
scenes without a manifest still load from the `.db`). When assets are
renamed/moved, the automatic save keeps it up to date.

**Saving without leaving (Ctrl+S).** The editor saves the whole project
(scene + manifest + window/gizmo/camera settings) with `Ctrl+S`, besides the
automatic save on exit. The shortcut **always** works, even while you type in a
text field: saving takes no key away from the field, which avoids losing the
change you just typed (rename an object and save without clicking elsewhere).
`Ctrl+Z` and `Ctrl+Y` are left to the field, which has its own undo/redo there.
If no project is open, the status bar warns you instead of ignoring the
shortcut.

---

## 3. Editor tour

At the top is the **menu bar** (File, Edit, GameObject, Windows, Gizmo, Android and
Help). **Edit** has Undo, Redo and Delete selected; **GameObject** creates a simple
object or a camera; **Help** shows the current keyboard shortcuts and the engine
version. Below it, the **toolbar** picks the gizmo tool (Move, Rotate, Scale) and its
axes (Local or Global), has the simulation buttons in the middle (Game and Debug; while it runs, Pause,
Reset and Stop). The project name and its type (2D or 3D) show on the right of
the menu bar. At the very bottom, the **status bar** shows the latest log message and
the number of errors and warnings, plus frames per second; clicking it opens the **Log** tab of the Console.

The default panels are **Hierarchy** and **Project** on the left, **Scene view**
in the middle, **Inspector** on the right, and **Content** and **Console** at the
bottom.

Above the image, the **scene view bar** has three groups. **Escritorio |
Telefono** (desktop or phone) chooses whether the scene is shown as on the
computer or inside the phone simulator. **Shaded | Wireframe** draws objects
with their materials and lights, or only with the edges of their triangles.
**Grid** and **Gizmos** turn each aid on or off separately: Grid hides the
editor floor, and Gizmos hides the move arrows, the axis guide and the markers
of lights, cameras and colliders (clicking an object still selects it).
Wireframe only changes the scene view (camera previews and the game stay shaded)
and does not appear on OpenGL ES (Android), which cannot draw edges.

**Statistics**, in the same group, shows at the top left of the view how long each frame takes, how much is drawn (draw calls, triangles, objects, shadow passes) and how long physics takes, averaged over the last 60 frames. What the editor previews draw is counted separately. The same numbers are available through the `stats` command of the control channel.

**Project performance** (Project menu) gathers the game's performance switches: a profile (low, medium, high or custom) and checkboxes for drawing (skip what is outside the camera or far away, minimum on-screen size, back faces, instancing, static batching, occlusion), quality (levels of detail, particles far away, animations outside the camera), shadows (distance, reusing shadows that did not change, maximum resolution) and physics (steps per second, substeps, smoothing, letting still bodies sleep). **Save** writes `Memory/Rendimiento.json`, which the export copies next to the game. Without that file the defaults apply: every optimization on except occlusion. Options the engine does not apply yet say "no effect yet".

**Clip large meshes by pieces** is on by default. **Occlusion** (off by default) skips objects that are behind others: it uses the depth of a previous frame, reduced to a small image, and needs **Sort objects** or instancing. If the camera turns or moves fast it skips nothing until the next frame; an object that suddenly appears may take one frame to show. Skipped objects are counted in the statistics as `occlusion`.

**Clip large meshes by pieces** splits every mesh with more than 8192 triangles (without bones) into pieces of up to 124 triangles and draws only the visible ones: pieces outside the camera, facing away (with back faces culled) or hidden (with occlusion) are skipped. It does not apply to copies drawn with instancing or to simplified levels of detail. The statistics count it in `clusters`.

**Back faces**: with the checkbox on, the back faces of models are not drawn (almost half of the triangles). It is on by default. A material with **Double-sided** (Material checkbox) draws both faces anyway: use it for leaves, cloth or planes seen from both sides. If a model has flipped faces (it would look inside out), the console warns when it is loaded. **Sort objects when drawing** draws near objects first, grouped by material, and leaves transparent objects for last, back to front: transparent objects look right through others and each pixel is painted fewer times. It is also on by default. **Instancing** (on by default) draws in a single call all visible copies of the same model whose materials have equal values: a thousand identical boxes cost almost as much as one. It is not used for bone-animated models, transparent objects or the selected object. **Reuse shadows that did not change** (on by default) does not redraw a light's shadow map if neither the light nor anything casting shadows within its reach changed since the previous frame: it looks the same and a still scene spends almost nothing on shadows. A bone-animated model within reach makes that light redraw every frame. **Generate automatic levels of detail** (on by default, under Levels of detail) simplifies meshes with more than 512 triangles when they load: an object that looks small on screen draws half, a quarter or an eighth of the triangles. A higher **bias** lowers detail sooner. The selected object is always drawn in full.

| Key / action | Function |
|---|---|
| `W` `A` `S` `D` | Move the editor's free camera (normalized diagonals). Only in Editing or Debug, with the interfaces hidden (`E`) or the right button held on the viewport |
| `Space` / `Left Shift` | Move the camera up / down (same condition as `WASD`) |
| Mouse / right click | The mouse only moves the camera with the cursor hidden (`C`) or while the right button is held; right click navigates **without** hiding the interfaces, and with a visible cursor it does not start orbiting (sensitivity in Options) |
| `E` | Show/hide only the GUI panels; when hidden the cursor stays visible and does not rotate the camera; it does not change gizmos, guides or visual markers |
| `C` | With the GUI hidden, toggles hiding/showing the cursor. With the cursor hidden the mouse can look around freely and right click starts orbiting |
| `F5` | Start Debug: simulates physics, scripts and audio, and lets you edit the scene |
| `F6` | Pause/resume the active simulation without restarting it (Debug or Game) |
| `F7` | End the simulation and restore the scene to its state before it started |
| `Ctrl+S` | Hot-save the project (scene + manifest + config) |
| `Ctrl+Z` | Undo the last editor action |
| `Ctrl+Y` | Redo the undone action |
| `Ctrl+C` / `Ctrl+X` / `Ctrl+V` | Copy / cut / paste the selected object of the hierarchy (see section 4) |
| `Ctrl+D` | Delete the selected object without a confirmation dialog (recover it with `Ctrl+Z`) |
| `Escape` | During Debug or Game: it goes to the game and does not end the simulation (end it with `F7` or the simulation panel). While editing: go back to the menu; in the menu: does nothing. With a menu or a popup open, it only closes it |
| `1` / `T` | Gizmo: translate (turns off the axis guide) |
| `2` / `R` | Gizmo: rotate (turns off the axis guide) |
| `3` / `U` | Gizmo: scale (the plain `Y` is used by the axis guide; turns off the guide) |
| `X` / `Y` / `Z` | Axis guide of the selected object (see below) |
| `G` | Local / world gizmo (gizmo and axis guide) |
| Click on object | Select in the viewport |

Outside a simulation, the scene bar offers **Debug** and **Game**. During
either mode, those buttons are replaced by **Pause/Resume**, **Reset** and
**Stop**. Debug keeps the usual editable mode: physics and scripts advance, and
the changes made during the simulation are discarded when it ends, and the
scene returns to its state before the start, just like in Game. The controls
are shown as icons and their name appears on hover. Game runs the scene
without allowing editing operations and hides the grid, gizmos, guides and
helper markers; the scene's objects and components are still drawn. **Reset**
restores the full state saved when the simulation started, without leaving it.

Clicking an object in the tree or in the viewport selects it; the Inspector
shows its components on the right. In the tree, the selection is confirmed when
the button is released: if the pointer moves at least 6 px while pressed, it
is treated as a drag and the object already shown in the Inspector is kept.
Clicking an empty area of the window deselects (to paste at the root or to
drop the selection).

**Several objects:** `Shift` + click (in the tree or in the view) adds objects
to the selection and `Ctrl` + click in the tree toggles one. With more than
one, the Inspector shows how many there are and only the components they all
have (no name, ID or tag, which belong to each object). What you change in a
component applies to all of them, only in the variable you touched (for
example, the scale does not move each one's position), and one `Ctrl+Z` undoes
it on all of them. **Add component** adds it to all that accept it and **Remove
component** removes it from all. What has no variable of its own (painting a
terrain or a tilemap) only changes on the main object, and the panel says so.

---

## 4. Objects and components

- **Creating objects:** "New GameObject" (creates a simple object in the scene that only has the `Transform` component).
- **Context menu in the hierarchy:** right-clicking an object shows four
  options: **Change ID**, **Rename**, **Unparent to root** and **Delete**.
  "Unparent to root" only appears when the object hangs from an intermediate
  parent: a direct child of the root is already at the top level, so there is
  nothing to unparent. Right-clicking an empty area of the panel shows "New GameObject".
- **Components:** `Transform`, `Color`, `Model`, `Material`, `Materiales`, `Light`,
  `CameraComponent`, `Grid`, `Skybox`, `SpriteRenderer`, `Animador2D`, `Tilemap`, `Terreno`,
  colliders (sphere / cube / mesh / tilemap / terrain), `RigidBody`, `AudioSource`,
  `InterfaceComponent`, `Canvas`, `RectTransformUI`, `ImagenUI`, `PanelUI`, `TextoUI`, `BotonUI`, `EmisorParticulas`, `Sombras` and `Script`.
- **Materials by region (`Materiales`):** each part of the mesh (the face of
  a cube, the part of a character) can have its own material and textures.
  The panel lists one entry per region; "Sync with the model" adds the regions
  declared by the model file, with the name of the material it brings. If a
  region has no material of its own, it is drawn with the object's single
  material.
- **Material preview:** the `Material` panel (and the panel of each region of
  `Materiales`) draws a **sample sphere** with the material being edited, with
  its own light. It redraws by itself when the material changes (color,
  shininess or texture), so you see the effect of the change without leaving
  the panel. The sphere uses the textures of the diffuse slot; the other slots
  are applied just like in the scene.
- **Inspector:** the object's name goes at the top (full width, with its ID in
  gray) followed by its tag. Each component is a box with a header: an arrow to
  fold it, its icon, its name in bold and a three-dot menu (or right-click on
  the header) with Move up, Move down and Delete component. Components that have
  an active switch (Rigid body, game interfaces) show it as a checkbox in the
  header. Inside the box each property is a row: the name on the left (38% of
  the width) and the value on the right. Vectors show X, Y and Z on a single
  row, each axis with a colored tab that can also be dragged to change the
  value. The `Transform` shows Position, Rotation and Scale; rotation is edited
  in degrees as Euler angles (it is still stored as angle + axis) and its
  changes can be undone with `Ctrl+Z`. The "Add component" button at the bottom
  of the list (or right-clicking an empty spot) opens the component menu. The
  icon comes from the component type (it is not saved in the scene) and the full
  image set is in `Imagenes/GUI-Image/Component-Image/`.
- **Inspector boxes:** a block with the object's icon sits left of the name; the
  tag is picked from a drop-down that also lets you type a new one. The panel
  uses a neutral gray palette and blue is kept for checkboxes, selection and
  focus. In **Model**, the Mesh row shows the file with its icon: drop a model
  on it from the explorer, or the round button opens the list of the project's
  3D models with a search box. In **Light**, Type is a drop-down, colors are
  swatches that open the picker (Diffuse also in hex) and attenuation goes in a
  collapsible section. In **colliders** the Radius is applied when you release
  the field or press Enter, with no Confirm button, and can be undone with
  `Ctrl+Z`; the same goes for changing the mesh.
- **Hierarchy:** drag an object onto another in the tree to reparent it; the
  engine rejects cycles and the root. "Freeze children" freezes the transform
  of the children while the parent is being edited.
- **Copy/paste in the hierarchy:** `Ctrl+C` copies and `Ctrl+X` cuts the
  selected object (the root is not copied). `Ctrl+V` pastes a deep copy
  (components included, with a new id): if an object is selected it goes in as
  its child, if nothing is selected it goes to the root. The clipboard is kept
  so you can paste several times; cutting empties it on paste (it is a move).
  Pasting onto the object itself or onto one of its descendants goes to the
  root (this avoids hanging the duplicate from its own subtree).

### Prefabs: reusing whole hierarchies

A **prefab** stores an object (root) with all its children, components and
properties (name, tag, Transform) in a `.prefab` file under the project
assets' `Prefabs/` folder (`src<Project>/Prefabs/`, visible in the content
browser). Instantiating it creates a deep copy in the scene with new IDs; the
original is not touched.

**Creating a prefab**

1. Select the root object in the hierarchy (**Hierarchy**).
2. Right-click the object and choose **Create prefab**.
3. Type the name and confirm. The file appears in
   `Prefabs/<name>.prefab` inside the project assets and is listed in
   the content browser.

**Instantiating a prefab**

Drag the `.prefab` from the content browser and drop it:

- onto the **scene** (viewport): the instance appears where the mouse points;
- onto a **hierarchy row** or onto an object's **Inspector**: the
  instance goes in as a **child** of that object.

The instance stays selected and keeps the **name, tag, Transform, full
hierarchy and all the components** of the original prefab. The `.prefab` can be
in any folder of the project: it is resolved by its path, not by its name.

### Dragging files onto the scene and the Inspector

Any file in the content browser can be dropped onto the scene: the editor
recognizes its type and creates an object with the matching component, at the
point of the game plane under the mouse (z = 0 in 2D, y = 0 in 3D). While you
drag, a note next to the cursor tells what will be created. Ctrl+Z undoes the
creation.

| File | Object created |
|------|----------------|
| `.prefab` | prefab instance |
| `.obj` `.fbx` `.gltf` `.glb` `.dae` `.3ds` `.blend` ... | object with `Model` |
| `.png` `.jpg` `.tga` `.bmp` ... | object with `SpriteRenderer` |
| `.wav` `.ogg` `.mp3` `.flac` | object with `AudioSource` |
| tileset `.json` (Tiled style) | object with `Tilemap` and a 16x16 layer |
| particle profile `.json` | object with `EmisorParticulas` |
| `.html` | object with `InterfaceComponent` |
| `.cpp` / `.java` | object with `Script` (if dropped **onto an object** of the scene, the script is added to that object) |

Dropped onto the **Inspector** (anywhere that is not a component's own field)
or onto a **hierarchy row**, the file is applied to the object: it replaces the
path of the component of that type if it already has one, or adds the
component if not.

**Prefab library (`PrefabLibrary`)**

- When a `.prefab` is dropped, the library loads it from disk at that moment
  (there is nothing to refresh by hand): the content browser already shows
  what is in `Prefabs/`.
- It keeps an **in-memory cache** (`std::unordered_map<string, Prefab>`) so
  that instantiating is instant after the first time.
- **Automatic validation** before caching: it rejects files with a wrong magic
  number, an incompatible version, truncated files or files without objects
  (numObjetos = 0). Invalid files are logged to the console and do not enter the cache.

**File format (.prefab)**

- Binary, same scheme as scene serialization (preorder with `=>` / `<=`
  markers), but **only the prefab's subtree**, not the whole scene.
- Header: magic `0x42415250` ("PREB") + version `1`.
- For each GameObject: state, id, tam, inputName, tag + component list
  (length + typeName + component data) + recursive children.
- Components use `ComponentFactory::create()` + `loadComponent()` to
  deserialize (Transform, Color, Model, etc.). Unknown components abort the
  load.

**Differences from copy/paste (Ctrl+C / Ctrl+V)**

| Aspect | Copy/paste | Prefab |
|---|---|---|
| **Scope** | Only the selected object (no children) | Root + **all descendants** |
| **Persistence** | Current session only (clipboard) | **File on disk** (`src<Project>/Prefabs/`) |
| **Reuse** | Once per paste | **Unlimited** (multiple instances) |
| **IDs** | New on every paste | **New on every instantiation** (SceneRegistry) |
| **Workflow** | Quick, ad hoc | **Predefined**, versionable, shareable |

**Good practices**

- Use descriptive names: `Enemigo_Base`, `Arbol_Pino`, `Item_Medkit`.
- To rename or delete a prefab, do it from the content browser
  (like any other file): the library validates the file before caching it
  and discards corrupt ones.
- If you move or rename the `Prefabs/` folder from the browser, the
  `.prefab` files move with it.
- IDs are regenerated on instantiation: they do not collide with the original
  or between instances.

---

### Floor grid

The scene comes with an object called **"Grilla"** with the `Grid` component: it
is the editor's floor and it is always drawn while the component is visible and
the **Grid** button of the scene view is on, except during Game, when it is
hidden together with the other visual aids of the editor. Its Inspector panel
has only two controls:

- **Visible**: turns the grid on or off.
- **Color**: the color of the lines. The factory one is an almost white ice
  white (`0.88, 0.91, 0.89`).

There is no size or spacing: the grid is **infinite** with a fixed density
(minor lines every unit, a major line every five). The circle in which it is
drawn follows the camera and the lines **fade with distance**: opaque up to
40 units from the camera and fully faded at the horizon, at 150 units, which is
also the limit: nothing is drawn beyond it. The scene render and the camera
previews use that same horizon as a radial limit, with the same fade up to the
edge, even if the camera has a larger `Far Plane`; the camera's configurable
value is not changed. The grid's three axes (X red, Y green, Z blue, the same
colors as the gizmo) are drawn thicker and their brightness is adjusted so they
always stand out against the grid color.

The `Grid` component can be added to any object from "Add component", but only
the **first** object of the scene that has it is drawn, and always with the
same density and the same horizon.

### Axis guide (`X` / `Y` / `Z`)

With an object selected, `X`, `Y` or `Z` draw the line along which that object
can move: the pressed key is the axis that varies and **the other two
coordinates stay fixed** at the object's values.

For example, an object at `(3, 2, -5)` and `X` is pressed: the line is `(t, 2, -5)`
for every `t`. That is, the object only moves in X and its height (Y) and its
depth (Z) do not change. With `Y` the effect is the opposite: X and Z stay fixed.

- Each axis has its color (X red, Y green, Z blue, the same as the grid axes
  and the gizmo) and the line reaches the **horizon**, fading with the same
  criterion as the grid: opaque near the camera and fading out at the same point
  where the floor ends. So the guide reads as an axis that crosses the whole
  scene, not as a short stick stuck to the object. If the grid color looks like
  the axis color, the engine adjusts the guide's brightness until they can be
  told apart.
- It is a toggle: pressing the same key twice turns it off. When it is turned
  on or off a note appears in the status bar saying which guide is on and along
  which axis the object can move. It also turns off by itself when another
  object is selected, when the interfaces are hidden with `E` and when going
  back to the menu with `Escape`.
- With the guide active the gizmo is **not hidden**: only the arrow of the
  chosen axis remains, and it is the grab handle. Drag that arrow and the
  object moves along that single axis, without leaving the line.
- Choosing another gizmo operation (`1`/`T`, `2`/`R`, `3`/`U`) turns off the
  guide: if the user asks to rotate, scale or move on all three axes, "only
  this axis" no longer applies.
- `G` toggles between **world** (the line follows the world axis) and **local**
  (the line follows the object's axis, rotated with it), just like the gizmo.
  The object's scale does not lengthen the line.
- It only appears in the main viewport, not in the camera previews, and it does
  not need `Ctrl` (`Ctrl+Y`/`Ctrl+Z` are still redo/undo).

---

### Skybox (six-face cubemap)

The `Skybox` component replaces the gradient sky with a six-face image. It is
added from "Add component"; there is no limit to how many Skyboxes the scene can
have, but the one drawn is the **first visible object** that has it, just like
with `Grid`.

- **Visible**: turns the cubemap on or off. When off, or with an unassigned
  slot, the gradient sky of section 12 is drawn again.
- Six text fields with the path of each face: `Face +X (right)`,
  `Face -X (left)`, `Face +Y (top)`, `Face -Y (bottom)`, `Face +Z (front)` and
  `Face -Z (back)`. Paths are **relative to the project** and are stored
  relative to the assets root, like the mesh, the textures and the script:
  the scene stays valid if you rename or move the whole project, and the
  references update by themselves if you move or rename a face from the
  browser. A path written with either `/` or `\` also works.
  The supported formats are those loaded by the image engine (PNG, JPG, TGA,
  BMP, PSD, HDR).
- **Choosing the file with the browser**: each field has a `...` button that
  opens a picker inside the editor, with folders first and a text filter. It
  starts in the folder of the face you are editing (if it has no path, at the
  project's assets root); you navigate with double click or with the `Up`
  button, and choose with double click or with the `Choose` button. There is no
  need to type or remember the path.
- **Drag and drop**: you can also drag the file from the browser and drop it
  directly onto its face's field, just like the mesh and the script.
- The panel warns about the two conditions that make the engine discard the
  cubemap without saying anything on screen: how many faces are still
  unassigned, and whether any of them is not the same size as `+X`. When that
  happens it tells you the resolution of each one. The size is measured in
  **pixels**, just like the render check, reading only the file header: it
  does not decode the image. File size is not compared, because two identical
  images with different compression weigh differently without being different
  sizes.
- All six faces must be the **same size**: if one is missing, unreadable or
  does not match the others, the engine warns once per set of faces and draws
  the gradient instead.
- The image is decoded and uploaded to the graphics card **only once** per set
  of faces; it is uploaded again only if one of the paths changes or a file is
  rewritten, so editing the scene with a loaded Skybox has no extra per-frame
  cost.
- The cubemap **follows the camera**: it is drawn as if it were infinitely far
  away, so **moving** does not bring it closer or farther, but **turning** does
  sweep across it, so clouds and the sun are seen from the right angle
  depending on where you look. That is what makes an image sky feel like a sky
  and not like a wallpaper. It appears both in the main viewport and in the
  previews.

### Shadows (shadow cast by a light)

The `Sombras` component is added **to the same object that has the light** and
tells it to cast shadows on the scene. The engine draws the scene from the
light's point of view, stores that depth in a map and, when drawing the meshes,
looks up the map to darken whatever is hidden.

- It is only offered on **3D objects that already have a light**; the panel
  appears in that object's Inspector.
- **Casts shadow**: turns that light's shadow on or off. When off, the light
  still lights the same way, just without a shadow.
- **Resolution**: side of the shadow map in pixels (256 to 4096). A larger map
  gives sharper edges at the cost of more memory and more drawing time.
- **Bias**: how far, in world units, the point that receives the shadow is
  moved toward the light before comparing. Without it, the very surface that
  casts the shadow shadows itself (shadow "acne"). The default value (0.03)
  works for almost any scene: if the shadow looks speckled, raise it a bit; if
  shadows detach from the objects, lower it. Scenes saved with earlier
  versions take the default value.
- **Strength**: how much the shadowed area darkens. 0 leaves the shadow without
  effect and 1 makes it full.
- **Radius** (directional light only): half-side of the shadowed area. The
  shadow covers a box of side `2 * radius` centered on the point the camera
  looks at, on the ground even when the camera is high: a large radius covers
  more of the scene, with less effective resolution. The framing snaps to the
  map's texel grid, so the shadow does not "shimmer" when the camera moves.
- **Distance** (spot and point): reach of the shadow, in units from the light.

Each light type uses its projection:

- **Directional**: orthographic, centered on what the camera looks at; its
  depth covers the whole scene, so things far toward the light also cast.
- **Spot**: perspective covering the light's cone (its cutoff angle).
- **Point**: a 6-face cubemap that stores the distance to the light, with
  soft filtering at the edge.

Objects with `Model` (the same mesh that is drawn) and terrains cast shadows.
Whatever is outside a light's volume is not drawn into its map. At the edge of
the directional area and near the reach of spot and point lights the shadow
fades out instead of cutting off abruptly.

The bias grows on surfaces that are tilted relative to the light, and the
sampled point is shifted about one map texel along the normal: this avoids
acne without detaching the shadow from the objects, at any distance from the
light.

Engine limit:

- At most **4 shadow maps** at a time. If there are more lights with shadows,
  the ones left out are reported on the console (the first 4 are the ones that
  cast).

The shadow belongs to the light that has it: if there are two lights in the
scene, each one only shadows what it lights.

### Terrain (heights, layers, holes and brushes)

The `Terreno` component draws a large ground from a heightmap, Unity style.
The heavy data (16-bit heights, layer paint and holes) is stored in a
`.ftern` file of the project; the scene stores the path, the size and the
layers.

- **Create:** add **Terrain** to a 3D object. Under **Generate** pick the type
  (mountains, hills, island, desert, mesa, volcano or plain), the resolution
  (2^n + 1 vertices per side, from 33 to 4097), the size and the seed, and
  press **Generate terrain**; **Create flat** makes a flat one at the **Flat
  level** height (half the height by default, so the ground can be sunk with
  **Lower** as well as raised). The file is
  written to `Terrenos/<object>.ftern` inside the project assets. You can also
  drop an existing `.ftern` on the **.ftern file** field.
- **Vertices:** under **Data**, **Vertices per side** changes the vertex
  count of an existing terrain (33 to 4097) without generating it again: pick
  the value and press **Apply**. Heights are resampled; paint and holes are
  kept. Fewer vertices lose relief detail; undo with Ctrl+Z.
- **Size:** width, height and length in local units. The `Transform` places,
  rotates and scales the terrain like any other object.
- **Layers:** a list of paint layers that starts with four (grass, rock, sand
  and snow). **Add layer** appends another one (up to 256) and **Remove
  layer**, inside each one, deletes it: its paint goes to the other layers.
  Adding and removing are undone with Ctrl+Z. Each layer has a **Name**, a
  color and, optionally, a texture repeated every **Texture size** units; the
  color tints it. On slopes the texture is also projected from the sides so it
  does not stretch. Each layer takes one byte per texel in the `.ftern`, in
  groups of 4.
- **Brushes:** with the panel expanded, pick a brush and paint on the terrain
  with the left click. **Raise** and **Lower** lift or sink the ground; **Set
  height** brings it to the chosen **Height** (Ctrl + click picks the height
  at the point); **Smooth** averages each point with its neighbors; **Paint**
  increases the weight of the chosen **Layer**; **Hole** cuts the terrain out (it
  is neither drawn nor collides; useful for the entrance of a cave built from a
  model, since a height-based terrain cannot have a ceiling) and **Fill** closes holes. **Radius**,
  **Strength** and **Hardness** (the part of the radius with full effect) are
  set in the panel. Shift inverts the brush, `[` and `]` shrink and grow the
  radius and Esc releases it. Ctrl+Z undoes a whole stroke.
- **Save:** changes stay in memory until **Save data** or until the scene is
  saved, which also writes the `.ftern`.
- **Level of detail:** near the camera the terrain is drawn with full detail
  and far away with fewer triangles; the change between levels is gradual,
  without pops. **Detail distance** sets how far full detail reaches
  (0 = automatic).
- **Collision:** add **TerrenoCollider** and a `RigidBody` (see section 7).
- **Shadows:** the terrain receives and casts shadows from lights with the
  `Sombras` component; light goes through its holes.

## 5. Undo / redo of editor operations

All editor operations are wrapped in commands (Command pattern) that support
undo and redo. `EditorController` owns a `GestorComandos` that keeps two stacks
(undo/redo) with at most 50 entries; every new action invalidates the redo
stack.

| Action | Command that wraps it |
|---|---|
| Create object | `CrearObjetoComando` |
| Delete object | `BorrarObjetoComando` |
| Duplicate object (paste) | `DuplicarObjetoComando` |
| Reparent (drag in the hierarchy) | `ReparentarComando` |
| Change transform (position/rotation/scale) | `TransformComando` |
| Add component | `AgregarComponenteComando` |
| Remove component | `QuitarComponenteComando` |
| Adjust a component variable | `AjustarVariableComando` |
| Change an object's tag | `EstablecerTagComando` |
| Clear scene (delete every non-root object) | `LimpiarEscenaComando` |

**Command attributes:** every command captures the state before mutating it
(parent position, object id, previous transform, components) and stores it by
value so it can be restored exactly. The scene root (id=0) is excluded from
delete/clear by design.
Commands mutate through the editor's door (`EditorController`): they
unregister and re-register the bodies in physics and clear the selection, so
undo never leaves ghost bodies in the world. Entering or leaving a simulation
clears the history (the stored ids expire with the restore).

**Moving an object with the gizmo can be undone too:** when a drag starts a
snapshot of the transform is taken and, when it is released, **a single**
`TransformComando` is recorded with the initial and final state (not one per
frame), so `Ctrl+Z` puts the object back where it was before the move. A click
on the gizmo without dragging does not create history.

**Status bar note:** `Ctrl+Z` and `Ctrl+Y` leave a short message (4 s) with the
description of the applied command, for example `Undo: Transformar: Cubo`, or
`Nothing to undo` / `Nothing to redo` if the stack was empty: the shortcut never
fails silently.

**Known limitation:** dragging a *collider's local offset* (the gizmo that
edits the component, not the object's transform) does not create a command yet.

---

## 6. Assets by drag & drop

### 6.1 Moving and copying inside the browser

The **Content** panel shows the name of the folder it is displaying in
its top bar (hover over it to see the full path). There are two views of the
same tree -- that window's grid and the tree on the left -- and dragging a file
or a folder works for both:

| Drop target | Result |
|---|---|
| A **folder** cell of the grid | Moves the item into that folder |
| A **folder** row of the tree | Moves the item into that folder |
| The empty space of the grid | Moves the item to the folder being viewed |

Dropping onto a tree row **always moves** (cut and paste): there is no copy
option towards the tree, with or without Ctrl. Inside the grid —onto a folder
cell or onto the empty space— holding `Ctrl` (or `Cmd` on macOS) makes the
drag **copy** instead of move; the tooltip tells which of the two will happen
before you drop.

Moving immediately updates the scene references that pointed to the old path
(meshes, textures, script sources) and saves the scene; copying changes no
path, so there is nothing to rewrite. `SceneAssets.json` is regenerated with
the save.

Two cases are rejected on purpose, without touching the disk:

- **Occupied target:** if the target folder already has an item with that
  name, the move is cancelled and the original stays intact. Nothing is
  overwritten.
- **Folder into itself:** dropping `Assets` onto `Assets/Modelos` (or onto
  itself) is cancelled, both when moving and copying. If it were allowed, the
  copy would find itself as it advances and would leave the tree half done on
  disk.

### 6.2 Dragging an asset onto a component

The file browser (tree + grid) emits the ImGui payload `ARCHIVO_PATH` (the
asset's full path) when dragging. Receivers in the editor:

| Drop target | Component | What it stores |
|---|---|---|
| **Mesh** row of the Model panel | `Model` | full path (4096 buffer) |
| Inspector **Script** panel | `Script` | full path of the source (`std::string`) |
| Inspector **Audio source** panel | `AudioSource` | path of the audio file |
| Inspector **Music** panel | `Musica` | path of the track (added to the list) |
| **Interface** field of InterfaceComponent | `InterfaceComponent` | path of the `.html` (not assigned if it is not `.html`) |
| Inspector **Tilemap** panel | `Tilemap` | path of the JSON tileset (not assigned if it does not validate) |
| Inspector **Prefab** panel | `Prefab` | instantiates the whole prefab (hierarchy + components) |

Every receiver stores the value in a `std::string` or in buffers of at least
4096 bytes, so long paths are not truncated (the `Model` component was the only
one with a 100-byte buffer and it was enlarged to 4096).

**How to use it:**

1. Copy your assets into the project folders (or create them with "New folder" /
   "New file"); the FileSystemWatcher rescans when it detects external changes.
2. Select the object and drag the asset onto the matching control of the
   component's panel ("Drag a model", Script source field, audio source
   button, Music track area, Interface dropdown).
3. The scene stores the path; it is resolved again on reload.

**3D models (.obj/.fbx/... supported by Assimp):**

1. In the hierarchy (**Hierarchy**), select the object that will hold
   the model or create it (right click → **New GameObject**).
2. **Add Component → Model**: the Inspector's **Model** panel appears with the
   "[Drag a model]" button.
3. Drag the `.obj` file from the browser and drop it onto that button: the
   panel stores the path and the model is drawn in the scene with the object's
   transform.
4. If you cannot see it, check that the camera points at the object and that
   the object has a **Transform** with the expected scale/position.

Important: dropping an `.obj` (or any asset) onto the **Content** panel only
moves or copies it between project folders; **it does not place it in the
scene**. To instantiate it as a 3D model use the object's **Model** panel in
**Hierarchy** (above).

**Instantiating a prefab by drag & drop:**
1. In the browser, find a `.prefab` file in the `Prefabs/` folder of the
   project assets.
2. Drag it and drop it onto any object of the **Hierarchy** panel
   (the scene hierarchy).
3. The instance is created at the scene root and selected
   automatically.

 **Creating and painting a Tilemap:**

 1. **Prepare the tileset**: the image (PNG, JPG...) with the tiles in a grid
    is enough. When you drop it onto the Tilemap panel, the tile size is asked
    for and `<image>.tileset.json` is generated next to it. A hand-written
    Tiled-style `.json` also works, with `image` (path relative to the PNG),
    `tilewidth`/`tileheight`, `imagewidth`/`imageheight`, optional
    `margin`/`spacing` and `tiles[]` with the property `solid: true` on the
    tiles that must collide.
 2. Drag the tileset `.json` from the browser onto the **scene**: an object is
    created with `Tilemap`, that tileset and a 16×16 layer. (You can also
    create an object, do **Add component → Tilemap** and drop the `.json` or
    the image onto the panel.)
 3. In the **Inspector's Tilemap panel**, **Layers** section: choose the active
    layer or add another with its width × height; **Vis** hides it and **Col**
    marks it for collision.
 4. **While the Tilemap panel is expanded, the brush is active**: the object
    keeps the focus (a click on the scene does not deselect it) and you paint
    directly on the scene. Collapsing the panel or pressing **Exit brush** (or
    **Esc**) turns it off; choosing a tile from the **Palette** or **Resume
    painting** turns it back on.
 5. Tools: **Brush** (click or drag), **Eraser**, **Fill** (fills the
    contiguous region of the same tile) or **Rectangle** (drag from one corner
    to the other).
 6. **Shift + drag** selects a rectangle of cells and **Ctrl+D** deletes that
    selection (Esc releases it). The cell under the mouse and the layer border
    are marked on the scene. Every stroke and every deletion is undone as a
    whole with **Ctrl+Z**.
 7. For physical collision: **Add Component → TilemapCollider** (requires a
    Tilemap on the same object) → in its panel click **Reload collision**
    (rebuilds the boxes from the current solid tiles).

### 6.3 Bringing in files from the operating system

The editor's browser also accepts files and folders that come from
**outside** the project: from the system file browser or from the system
clipboard.

| How | Where it lands |
|---|---|
| **Drag** files from the system browser onto the editor window | They are copied into the folder being viewed in the **Content** panel |
| **Ctrl+V** with the **Content** window focused | They are copied into the folder being viewed |

Details worth knowing:

- **The target is the visible folder**, the one shown in the window's top bar.
  If no folder is visible, the drag is ignored.
- **Nothing is overwritten.** If the target folder already has a file with that
  name, the new one gets a free name: `notas.txt`, `notas (1).txt`,
  `notas (2).txt`... The file that was already there keeps its content. It is
  the same policy the system browser applies.
- **Folders are copied whole**, with all their contents.
- **The result is reported in the status bar** (*Log* tab of the Console), whether the
  import worked or some item could not be copied. An item that fails does not
  prevent the others from being copied.
- Importing changes no scene path (no asset moves), so the scene is neither
  rewritten nor saved by itself.
- Copying a **folder** refreshes the folder tree on the left; copying only
  files does not need to, because files do not show up in the tree.

**Platform limitations:**

- On **Windows** the file clipboard is a list of shell paths: `Ctrl+V` works
  with whatever was copied or cut in the file browser.
- On **Linux** the file clipboard is text (`text/uri-list`). It depends on the
  system file browser making it available: if there is nothing, the engine
  reports "The system clipboard has no files." instead of failing. Dragging
  files onto the window does work on any desktop.
- On a machine **without a desktop** (a server) there is no clipboard: the
  engine says so and keeps working normally.

---

## 7. Physics

- Sphere, cube, mesh or `TilemapCollider` colliders (boxes per run of solid
  tiles); with a `RigidBody` they take part in the Bullet simulation. It only simulates in **Debug** or **Game**: while editing the
  gizmo moves the object and the engine syncs collider/body/object with the
  owner's composed global matrix, so moving a collider does not desync the
  body.
- `TerrenoCollider` takes its shape from the `Terreno` of the same object,
  split into chunks: chunks without holes use a Bullet heightfield and chunks
  with holes a mesh without the cut cells. It is static only (the `RigidBody`
  is simulated with mass 0) and brushes rebuild only the chunks they touch.
  Collision does not use all the detail that is drawn: it takes one height
  every 2, 4, 8 or 16 points until cells are at most 0.5 m (a terrain whose
  cells are 0.5 m or larger collides with all its points). This way a very
  detailed terrain does not slow physics down: there are far fewer triangles
  to test under each body.
- Each collider has **Visible in scene**, which keeps its wireframe visible as
  a debugging aid even when its object is not selected. The option is saved
  with the scene and does not depend on the offset gizmo.
- **Active** in `RigidBody` enables or pauses that body's participation in
  Bullet. The state is saved with the scene; older scenes load the bodies as
  active.
- `RigidBody` panel: **Mass** (`0` = static), **Use gravity** + **Gravity
  scale** (multiplies the global gravity: `1` = same, `0` = floats), contact
  **Friction** (`0` = slides) and **Freeze position/rotation** per X/Y/Z axis.
  Everything is saved with the scene; older scenes take the default values
  (normal fall, friction `0.5`, no freeze).
- The world's **global gravity** starts at `(0, -9.81, 0)` (Earth's, in
  m/s^2), it can be changed (also from scripts) and is re-applied to each body
  according to its scale when it changes. Up to the previous version it started
  at `(0, -1, 0)`: a game that depends on that slow fall can set it with
  `fijarGravedadGlobal(0, -1, 0)` at the start.
- The simulation advances with a **fixed step** (60 per second by default): if
  a frame takes longer, several steps are taken (up to 8 by default) so that
  simulated time follows real time. Both values are changed in **Project
  performance** (Physics). If a frame needs more steps than the cap, the view
  statistics warn about it: the simulation runs slower than the clock. There
  you can also turn off sleeping for still bodies and the **invisible floor**
  (a plane at y = -1 under everything, on by default).
- A **MallaCollider** hull keeps only the outer vertices of the model (the
  shape is the same and each contact costs less). With **Simplify
  MallaCollider hulls** (on by default), a hull with more than 64 vertices
  is replaced by an approximate one with few faces: about 15 times cheaper, with
  a barely different shape.
- **Collision layers**: each RigidBody picks its **Collision layer** (0 to 31)
  and **Project performance** (Physics > Collision layers) names the layers and
  sets which ones collide with each other. Two unchecked layers pass through
  each other and are never even compared, so it also saves time. Colliders
  without a RigidBody and the invisible floor are layer 0.
- **Continuous collision (CCD)** on the RigidBody: a very fast body (a bullet)
  can jump from one side of a thin wall to the other between two steps. With
  **Always** its path is checked every step; with **Automatic**, only when it
  moves more than half its radius in one step. Off by default.
- **Can sleep** (on by default): when off, that body never goes to rest even if
  it is still (useful when a script moves it without touching it).
- A RigidBody that uses a layer, CCD or cannot sleep is saved in a new format
  that earlier engine versions do not read; one that uses none of this is saved
  as before.
- **From scripts** (services v29): `raycastCapas(...)` works like `raycast`
  but only hits the layers in a mask (`mascaraDeCapa("Enemigos") |
  mascaraDeCapa("Paredes")`); `cuerpoDormido(objeto)` and
  `despertarCuerpo(objeto)` read and end the rest state; the **PasoFijo** event
  (`alPasoFijo` in C++, `Eventos.alPasoFijo` in Java/Kotlin) runs on every
  physics substep, for forces that must not depend on frames per second;
  `calidadPerfil()` and `calidadFijarPerfil("bajo")` change the quality
  profile for the current game session (not saved in the project).
- While the gizmo is being dragged, `stepSimulation` is paused (gravity could
  "eject" the object); when it is released, the simulation continues.
- Dedicated physics gizmo for the active collider.

---

## 8. Audio

- Audio files are referenced **by path**: there is no catalog or reserved
  folder. The file can be in any folder inside `src<project>/`
  (wav/ogg/mp3/flac).
- Add `AudioSource` to an object and **drag the audio file** from the file
  browser onto the component's panel, just like with scripts. The panel shows
  the assigned path; if the dragged file is not an audio format, the engine
  says so in the log and does not assign it.
- Adjust volume, loop, "play on enable" and **Spatial (3D)**: checked, the
  sound plays from the object's position and fades with the distance to the
  active camera; unchecked, it plays globally (2D), the same everywhere in the
  scene. In Debug and Game, the `AudioEngine` plays the file on its audio
  thread.
- The path is stored in the scene **relative** to `src<project>/`: moving or
  renaming the whole project keeps the scene working. In the exported game it is
  resolved against the game folder (the whole `src<project>/` is copied there).
- If the file does not exist, the engine warns in the log and does not play:
  the component stays silent.

### 8.1 Music: track list

- Add `Musica` to an object and **drag the music files** onto the panel: each
  one is added to the component's **ordered list** of tracks. The file can be
  in any folder inside `src<project>/`, just like sound effects.
- The list order is the order in which they play: `^` and `v` move a track and
  `x` removes it.
- Adjust **Volume**, **Fade (s)** (how long the crossfade between two tracks
  lasts), **Repeat the list** (after the last one it goes back to the first)
  and **Play on enable**.
- In Debug and Game the engine plays the first track and, when it ends, moves
  to the next one with a crossfade. The inspector's **Play** button starts the
  list at any moment; **Stop** stops it with the same fade.
- The list is stored in the scene **relative** to `src<project>/`, like the
  `AudioSource` path: moving or renaming the whole project keeps it working,
  and in the exported game it is resolved against the game folder.

---

## 9. Game interfaces (HUD)

This section describes the **web** interface (an `.html` page inside the
game). The **native** interface, drawn by the engine without a browser in
between, is in section 21.

- Add `InterfaceComponent` to a GameObject and drag an `.html` file onto the
  inspector's field. The `.html` references its CSS and JS through relative
  paths, like any other project asset.
- The inspector lets you set: **Active** (whether the interface goes into the
  HUD), **Anchor** (nine positions relative to the game area), **Offset** from
  the anchor, **Automatic size** (the one set by the `.html`'s CSS) or a fixed
  **Size**, and **Z** (stacking order between several interfaces).
- The scene gathers the active interfaces and sorts them by z for the game
  overlay, in front of the main camera. The overlay is visible in the exported
  game and, in the editor, during game mode (Play).
- **Placement**: the **Anchor** picks the corner, edge or center of the screen
  the view rests against, and the **Offset** shifts it from there in pixels
  (x to the right, y down). With **Automatic size** the view fills the whole
  screen and the anchor changes nothing.
- **Input in the game**: the mouse (movement, buttons and wheel) reaches the
  interface with the highest z under the cursor, in page coordinates, and that
  interface takes the keyboard focus. In the editor, with the mouse over a
  panel the interface receives no input.
- The dockable **Interface view** window shows the web view of the selected
  object's interface (editor preview): mouse and wheel work on the preview and
  the focus follows the mouse. Outside game mode the preview receives the state
  set by the scripts. Without a real web backend the window warns that there is
  no texture.
- **Hot reload**: when the `.html` is saved in an external editor, the view
  reloads by itself on the next frame (by `mtime`), without touching the
  component.
- The web engine is CEF (Chromium): it is built with `-DFUNSHI_CEF=ON` (requires
  `-DFUNSHI_WEBUI=ON`, which is on by default). Without CEF the engine keeps
  running with views without a texture (null backend): the cycle and the
  scripts work the same, nothing is drawn.
- A script can drive an interface: declare an `InterfaceComponent*` field with
  `REFLECT_COMPONENTE(campo, "InterfaceComponent")` and **drag the interface**
  from its inspector onto the field (just like with an object); the
  interface's inspector has a button that acts as the drag source. From the
  script, with the field's handle or `servicios->interfazDeObjeto("nombre")`,
  you change the visibility, set the state the page receives
  (`interfazEstablecerEstado` / `interfazEstablecerValor`) and read the output
  the page returns (`interfazValor`). See the services table in section 13.4.

---

## 10. Cameras

- `CameraComponent` with **live previews** (render to an FBO); full details in
  [CAMARAS_VISTAS_PREVIAS.en.md](CAMARAS_VISTAS_PREVIAS.en.md).
- "Use" in the camera panel marks it as active; the id is stored in the project
  configuration (`ConfiguracionProyecto.json`), with an automatic default if the
  id no longer exists when loading.

---

## 11. Saving and opening scenes

Saving is done from the scene's menu bar. Scenes are binary
(`Memory/Binarios/Scene`), serialized in preorder with `=>`/`<=` markers that
recover the full hierarchy (parents and children) recursively. At startup, the
editor loads the project's scene.

Every scene has an automatic root object called **"Scene"** (type
`ObjetoEscena`, no geometry) that groups all entities (objects, lights,
cameras) as children. Objects created without an explicit parent hang from
this root. The root does not appear in the inspector's flat list, but it
structures the hierarchy and is serialized (id 0).

> Scenes are not versioned yet (pending in the roadmap); when a component's
> binary format changes, old scenes can safely read truncated fields (the
> readers clamp with `std::min`), but the long value is lost.

### Saving the project in git

**File > Project Git** saves versions of the project with the system git and uploads it to GitHub. If git is not installed, the window says so (install it from git-scm.com).

- **Turn on git for the project** creates the repository in the project folder (branch `main`) with a `.gitignore` that leaves out the editor session files (`Memory/Diagnosticos`, `Memory/papelera`, `imgui.ini`, the undo history and screenshots) and a `.gitattributes` that marks scenes and images as binary. Scenes (`Memory/Binarios`), scripts and assets go into the repository.
- The first time it asks for a **name and an email** to sign the saves; they are stored only in that project.
- **Save version** saves the scene and the project (like Ctrl+S) and then every change in git with the written message.
- **Connect to GitHub**: with [GitHub CLI](https://cli.github.com) (`gh`) signed in, **Create repository on GitHub** creates it with the project name (private by default), connects it and uploads everything. Without `gh`, create an empty repository on the web and paste its address (`https://github.com/user/game.git` or `git@github.com:user/game.git`).
- **Upload** and **Bring changes** use your usual git credentials (the system credential helper or SSH keys): the engine stores no passwords and rejects an address with a user and password inside. Bringing only accepts changes that do not mix with yours; then reopen the project.
- Nothing is saved or brought while the game runs in the editor.

Projects with many large assets grow fast in git; for those, [Git LFS](https://git-lfs.com) is a good idea.

### 10.1 Export game (standalone distribution)

Menu **File > Export game** (the editor's top bar). It opens a modal dialog to
configure the export. The dialog shows which project is exported (the project
active at that moment):

| Field | Description |
|---|---|
| **Executable name** | Name of the final binary (without extension). |
| **Exported project name** | Name of the folder under `FunshiEngine-DATA/Exportaciones/`. |
| **Target platform** | Whatever the machine supports: on Windows, **Windows (native)** (an `.exe` with its DLLs next to it); on Linux, **Linux (native)** or **Windows (MinGW cross-compile)** (if the cross toolchain is installed). |

When you press **Export**, the engine:

1. Generates a temporary CMake project with `BUILD_RUNTIME=ON`: only the engine
   library (no editor executable, no tests) and an export with Java script
   support through JNI (`FUNSHI_JAVA=ON`; the project's `.java` scripts travel
   along and run at run time).
2. Builds the library and the game executable. The binary uses a dedicated
   entry point (`main_juego.cpp`) that does NOT include editor code
   (GUIManager, MenuGUI, panels): only the game runtime (scene, physics,
   scripts, render, input). At startup it reads `JuegoExportado.json` next to
   itself and goes straight into game mode.
3. Packages into `FunshiEngine-DATA/Exportaciones/<name>/` with a
   **simplified** structure (without replicating the editor's hierarchy):
   - Executable (`<name>.exe` on Windows, `<name>` on Linux).
   - `Assets/` directly at the root (models, textures, etc.).
   - `scenes/` with the project's scene (`Scene.db` and `SceneDir/`).
   - `scripts/` with the user sources (C++ and Java).
   - `cache/` with compiled script binaries (if any).
   - `include/` with the engine headers to compile scripts at run time.
   - `lib/` with the system `.so` files on Linux; on Windows the DLLs sit
     next to the `.exe`.
   - `JuegoExportado.json` (project metadata).

> The exported game **carries the DLLs it depends on**: the exporter reads them
> from the binary's import table (and from those imported by them in turn) and
> copies them from the toolchain folder (the C++ runtime and the libraries the
> engine links against). So the game starts on another machine without
> installing anything.
   
   Editor files are **NOT included**:
   `ConfiguracionProyecto.json`, `imgui.ini` or the
   `FunshiEngine-DATA/Proyects/` structure.

The dialog shows an **indeterminate spinner** (a fake progress bar) while the
build runs; the process does not block the editor. While the export is running
the dialog **cannot be closed** (neither with the X nor with Close); when it
finishes it stays open showing the result until the user closes it.

**What you see at each moment:**

- **Settings**: the form and, if the previous attempt did not get to export,
  the reason in red (for example, that there is no project or that its folder
  does not exist).
- **Exporting**: the spinner, the progress bar, the current stage (building,
  packaging...) and the last line of the log.
- **Result**: the export's final message (the folder where it was packaged, or
  the reason it failed), with the **Close** and **Export again** buttons (the
  latter goes back to the form with the same settings).

> If the dialog shows "Project: (none)" there is no active project to export
> from: choose or open a project before exporting.

**Export trace:** every export leaves its own log file in the engine's `logs/`
folder (`FunshiEngine-DATA/logs/Exportacion_<YYYYMMDD_HHMMSS>.log`, UTC
timestamp). It contains **everything printed to the terminal during the
build** (the CMake configure, the build progress, compiler and linker warnings)
together with the export log. The dialog's final message gives the exact path of
the file, and the stages are appended one after another (the configure does not
erase what the build wrote). It is the place to look when the export fails or
when the compiler warns about something.

> The build happens in its own directory, in the system temporary folder: two
> simultaneous exports do not step on each other (each one builds in its own)
> and no leftovers of failed exports stay there.

> The project's C++ scripts travel as sources and are compiled on the game's
> **first run** on the machine that runs it: a C++ compiler is needed there
> (`g++`/`cl` in the PATH or the `FUNSHI_CXX` variable). Later runs reuse the
> already compiled artifact.

**Requirements for the Windows cross-compile:** the MinGW toolchain
(`x86_64-w64-mingw32-g++`, `x86_64-w64-mingw32-gcc`, `windres`) and the engine
dependencies built for MinGW (GLFW, Bullet, Assimp).

**Launching the exported game:**
```bash
# Linux
./FunshiEngine-DATA/Exportaciones/MiJuego/MiJuego

# Windows
FunshiEngine-DATA\Exportaciones\MiJuego\MiJuego.exe
```

> The exported binary starts straight in game mode (double click, no
> arguments). It is a standalone executable, **not the editor**: it does not
> accept `--proyecto` and does not have the editor's structure.

---

## 12. Editor appearance and settings

The start menu's **Options** view has the **General** box at the top with the
language (Español, English, Português, Русский, Deutsch or 日本語; it changes the
texts instantly and is remembered when the editor is reopened) and five tabs
below it: Audio, Appearance, Controls, Shortcuts and Projects. Each tab is a box:

- **Audio:** *Master volume* (0.0 muted, 1.0 maximum): affects all the sound
  effects of the scene (`AudioSource`). It applies instantly and is kept when
  the editor is closed.
- **Appearance:**
  - *Light UI theme* — starts in **dark**.
  - *Black & white mode (UI and viewport)* — desaturates the whole interface
    and forces the viewport background and the grid color to **white with the
    light theme or black with the dark one**: in that mode the chosen
    background and grid colors are ignored, and with a white background the
    grid turns black (and vice versa), so it is always visible.
  - *UI accent color* — RGB only: each element's transparency is defined by
    the theme, not by the chosen color.
  - *Sky top color* — gradient color in the upper area of the viewport
    (dark gray by default).
  - *Sky bottom color* — gradient color in the lower area of the viewport
    (dark gray by default).
  - *Fade radius* (20 to 600 units): radius of the floor's horizon circle; the
    grid is drawn up to there and fades towards its edge.
  - *Reset appearance* — returns the whole profile to factory values (dark
    theme, no black & white mode, blue accent, dark gray sky).
  - *Interface scale* — *Automatic* (the default) takes the scale the system
    reports for the window's monitor; it can also be set from 75 % to 200 %. It
    enlarges or shrinks text, padding, buttons and panels together, so the
    interface is neither squashed on high-density screens nor huge on small
    ones. It applies instantly, follows the monitor if the window is moved to
    another one and is remembered when the editor is reopened. The general
    reset sets it back to *Automatic*.
- **Controls:** *Camera sensitivity*
  (mouse look, 0.02 to 5.0) and *Movement sensitivity* (`WASD` speed,
  0.1 to 5.0).

There is also a **Reset configuration** button (at the bottom, next to **Back**,
outside the tabs) that returns **all** settings to their defaults, keeping the
project name. It asks for confirmation before applying.

*Fade radius* is the radius of the floor's horizon circle, in world units: the
grid is drawn up to there and fades towards its edge, and the axis guide fades
out at that same circle. With a short radius the floor reaches less far and
fewer lines are drawn (smoother); with a long one it reaches farther and costs
more. The grid is rebuilt only when something that affects it changes (camera,
radius or color): with the camera still, editing the scene costs no new
geometry, although it is still better not to exceed the radius you need. The
fully opaque stretch is always the same fraction of the radius
(40 out of 150), so when you enlarge it the gradient grows with it instead of
stretching. The default value is 150 and *Reset appearance* puts it back there.

The editor uses the **Noto Sans** font (with Noto Sans JP for Japanese), so
texts with accents, Cyrillic or kana/kanji are shown without empty boxes. If the
`Fuentes/` folder is missing from the installation, the editor still starts
with Dear ImGui's built-in font.

Changes apply **live**, without restarting: the accent reaches **every** role of
the interface (buttons, dock tabs, input fields, sliders, checkboxes, links,
borders, separators and tables) and the factory bluish grays become neutral
gray, so no traces of the classic blue are left when you change color.

- The **sky** is rendered as a gradient between *Sky top color* and *Sky
  bottom color*. Both colors are stored exactly as the user picks them —a light
  sky is a valid choice— and the gradient blends them. In black & white mode both
  parts are forced to white (light theme) or black (dark theme). The gradient is
  drawn as the viewport's first pass, with the depth test on but without writing
  to it, so it stays behind the grid and the objects. If an object has a visible
  **Skybox** component with its six faces assigned, its cubemap replaces the
  gradient (see "Skybox (six-face cubemap)" in section 4).

- The sky color depends on **where the camera is looking**, not on the pixel's
  position on the screen: the shader unprojects each pixel to the far plane and
  uses the vertical component of that view ray. That is why the sky moves with
  the camera instead of being stuck to the screen like a desktop wallpaper. In
  practice:

  - Looking at the **zenith** you see the top color; looking at the
    **ground**, the bottom one.
  - At the **horizon** there is the blending band, and the pure colors appear
    about 20 degrees above and below it.
  - **Turning** the camera from side to side sweeps the gradient just like
    looking up or down; **moving** (translation) does not change it, because
    the view direction is the same.

- Persistence: the **appearance**, the language and the two sensitivities are
  stored in the general configuration, at the engine's data root
  (`FunshiEngine-DATA/Configuraciones/Configuracion.json` —next to the binary if
  the engine can write there, or in the user's data folder otherwise (see
  "Where the data lives" in section 2)—). The **gizmo** (operation and
  coordinate system), the **camera window**, the **window visibility** and the
  **active camera** are stored per project, in
  `Proyects/<project>/Memory/ConfiguracionProyecto.json`. Writing is
  **atomic** (temporary file + rename: a power cut does not leave a truncated
  JSON) and the general configuration is saved **lazily**: while you change
  options live it is written at most once every 250 ms, and always on exit or
  with Ctrl+S. It tolerates missing or corrupt files.

---

## 13. Scripts: concepts and life cycle

Game behaviors are written as **dynamic scripts**: `.cpp` or `.java` files
inside the project that the editor hot-compiles and runs during Debug and Game.

- They are created from the browser: right click on the current folder > "New
  script" and, in the dialog that opens, choose **C++ (`.cpp`)** or **Java
  (`.java`)** (the latter is available if the engine was built with JNI support).
- **The file name must be `<ClassName>.cpp`** (class == file name). The backend
  compiles the class as `FUNSHI_<ClassName>` through
  `-DFUNSHI_NOMBRE_CLASE=<ClassName>`.
- Life cycle in C++ (`IScriptBehaviour`): `onStart(owner)` when entering Debug
  or Game, `onUpdate(owner, deltaTime)` on every simulation frame, and the
  optional `onStop(owner)` when it ends.
- **SerializeField:** fields declared with the `REFLECT_*` macros appear
  editable in the inspector, are saved with the scene and survive hot reload
  (they are re-injected by field name).
- A GameObject can have several **Script** components. Each component keeps
  its own source, reflected fields and state; all of them are shown in the
  inspector and take part separately in the simulation life cycle.
- From the context menu of each Script component's header you can change its
  name; it is saved and organizes the panels without changing the class name of
  the source file. SerializeField fields appear inside the same panel, below the
  source, and their names and types remain available after reloading the scene.
- Rotation angles in the script API use radians even though the `Transform`
  component stores them internally in degrees.
- Hot reload by the source's mtime: during the simulation, saving the
  `.cpp`/`.java` recompiles and reloads the behavior keeping the values.
- The **Log** tab of the **Console** shows the toolchain (C++ compiler, javac, libjvm,
  cache) and the build/load result of every script in the scene.
- Load/build errors are reported in the **Log** tab of the **Console** and in the engine
  log (`logs/FunshiEngineGL_*.log` in the data folder, section 2); the
  component's panel does not repeat them: it keeps the assigned source and its
  SerializeField fields.

### Background tasks

A long computation (finding a path, generating a map, reading a large file)
does not have to stall the game. The script sends it to another thread and
gets the result back on the main thread:

```cpp
enSegundoPlano([this] { ruta = buscarCamino(destino); },  // another thread
               [this] { seguir(ruta); });                  // main thread
despues(2.0f, [this] { abrirPuerta(); });   // after 2 s of game time (pause does not count)
```

- The work must not use `api` or `servicios`: outside the main thread they do
  nothing and leave a warning in the log. Read the data first, compute, and
  apply the result in the second function.
- `enHiloPrincipal(f)` runs `f` before the next `onUpdate` and can be called
  from a background job. `cancelarTarea(id)` cancels; inside a long job,
  `tareaCancelada()` says whether to stop early. `esHiloPrincipal()` tells
  which thread you are on.
- Everything requested belongs to the script: it is cancelled automatically
  when the script stops, reloads or the scene changes.
- Java: `Nativo.tareaEnSegundoPlano(trabajo, alTerminar)`,
  `Nativo.tareaDespues(segundos, f)`, etc. Kotlin: `Tareas.enSegundoPlano({ ... }) { r -> ... }`.
  Rust: `ctx.tareas().en_segundo_plano(...)`.

### Network games

One player opens the game (server) and the others connect. Messages carry a
type (a name) and data built with `EscritorMensaje`; they are read with
`LectorMensaje` in the same order.

```cpp
void onStart(GameObject*) override {
    red().alConectarJugador([](int jugador) { /* someone joined */ });
    red().alRecibir("disparo", [this](int jugador, MotorScript::LectorMensaje& m) {
        float x = m.real();
        float z = m.real();
        disparar(jugador, x, z);
    });
    red().iniciarServidor(7777);              // or red().conectar("192.168.0.10", 7777)
}
// ...
red().enviarATodos("disparo",
                   MotorScript::EscritorMensaje().real(x).real(z),
                   MotorScript::CanalRed::EnOrden);
```

- `iniciarServidor(puerto, maxJugadores, clave, idJuego, dedicado)`: with a
  `clave` only players who know it can join; a non-zero `idJuego` keeps other
  games out; `dedicado` means the server does not play. `conectar(direccion,
  puerto, clave, datosEntrada)` accepts an IP or a host name; `datosEntrada`
  reaches the server, which decides in `alPedirEntrada`. `desconectar()` closes.
- Channels: `NoConfiable` (may be lost; for positions sent often, up to 1100
  bytes), `Confiable` (always arrives) and `EnOrden` (always arrives, in order).
- `enviar(jugador, ...)` sends to one player; `enviarATodos` sends from the
  server to everyone, or from a client to the server. The server is player 0.
- Notifications: `alConectarJugador`, `alDesconectarJugador(jugador, motivo)`,
  `alConectarse`, `alFallarConexion(motivo)`, `alPerderConexion(motivo)`,
  `alPedirEntrada(jugador, texto)` and `alEscenaListaEnTodos(escena)`. Each one
  returns an id for `quitarOyente`. Listeners belong to the script and are
  removed when it stops or reloads.
- The game keeps running across scene changes and during pause (messages that
  arrive while paused wait until the game resumes). It closes when the game
  stops.
- `miId()`, `jugadores()`, `ping(jugador)`, `perdida(jugador)` and
  `ultimoMotivo()` report the state of the game.
- The earlier network functions of the `servicios` table (`redIniciarHost`,
  `redConectar`, `redEnviar`, `redRecibir`...) still work.
- Java and Kotlin use the `Red` class: `Red.iniciarServidor(7777)`,
  `Red.alRecibir("disparo", (jugador, m) -> { float x = m.real(); })`.
  Rust: `ctx.red()` with `Escritor` and `Lector`.
- What travels are messages: each script decides which objects it updates with
  them. Objects are not copied automatically from one machine to another.

### Scenes and game data

A project can have several scenes. From scripts:

```cpp
escenas().cargar("Nivel 2");      // by name or id, at the end of the frame
escenas().cargarIndice(1);        // by position in the project list
escenas().recargar();             // the same scene from the start

escenas().alCargarEscena([this](const std::string& escena, const std::string& anterior) {
    // the new scene is open and all its scripts went through onStart
});
escenas().alDescargarEscena([this](const std::string& escena, const std::string& siguiente) {
    partida().fijar("vidas", vidas);  // before the scripts stop
});
```

- Only the first change request of each frame counts. `actual()`,
  `actualId()`, `actualIndice()`, `cantidad()`, `nombre(i)` and
  `existe(nombre)` describe the scene list. On entering Play,
  `alCargarEscena` arrives with an empty `anterior`.
- Background music keeps playing across a scene change if the new scene does
  not bring its own. If it has its own Music component, that one plays.
- **Game data:** `partida()` stores named values (number, text, yes/no or
  JSON) that carry over from one scene to the next and survive script
  reloads. They are cleared when the game stops.

```cpp
partida().fijar("vidas", 3);
partida().fijarJson("inventario", R"({"llaves":2})");
int vidas = static_cast<int>(partida().numero("vidas", 3));
partida().guardar("partidas/ranura1.json");   // relative to the game folder
partida().cargar("partidas/ranura1.json");    // on failure nothing changes
```

- **Over the network:** the server calls `red().cambiarEscenaParaTodos("Nivel 2")`.
  Everyone loads the scene and, once all are ready, the server receives
  `alEscenaListaEnTodos`. While a scene loads, incoming messages wait for the
  new scene's scripts, so none are lost. A player who joins late goes straight
  to the game's scene.
- Java: classes `Escena` and `Partida` (`Escena.alCargar((escena, anterior) -> { })`,
  `Partida.fijar("vidas", 3)`). Kotlin: `Escenas.alCargarEscena { escena, anterior -> }`
  and `Partida`. Rust: `ctx.escenas().al_cargar_escena(...)` and `ctx.partida()`.

---

## 14. C++ scripting: full reference

### 13.1 Template (identical to the one the editor generates)

```cpp
#include "Behaviour/IScriptBehaviour.h"

// El archivo debe llamarse <ClassName>.cpp. La macro FUNSHI_NOMBRE_CLASE
// se define en compilacion con el nombre real de tu clase.
class FUNSHI_NOMBRE_CLASE : public IScriptBehaviour {
public:
    // Campos SerializeField editables en el inspector:
    float velocidad = 5.0f;

    REFLECT_INICIO(FUNSHI_NOMBRE_CLASE)
        REFLECT_CAMPO(velocidad)
    REFLECT_FIN

    void onStart(GameObject* owner) override {
        (void)owner;
    }

    void onUpdate(GameObject* owner, float deltaTime) override {
        (void)owner; (void)deltaTime;
    }

    void onStop(GameObject* owner) override {
        (void)owner;
    }

    std::vector<::ReflejoScripts::DefCampo>
    camposReflejados() const override { return reflexion(); }
};

// Export requerida por el backend del motor; NO renombrar. Va FUERA de la
// clase, al final del archivo.
// En Windows/MSVC la fabrica tiene que viajar marcada con
// FUNSHI_COMPORTAMIENTO_EXPORT: sin ese atributo la .dll compila pero no
// exporta el simbolo y el motor no la encuentra (GetProcAddress). En
// MinGW/Linux/macOS el macro queda vacio (ahi se exporta todo solo).
extern "C" FUNSHI_COMPORTAMIENTO_EXPORT IScriptBehaviour* FUNSHI_CREAR_COMPORTAMIENTO(
    const MotorScript::ApiScriptGameObject* api) {
    (void)api;
    return new FUNSHI_NOMBRE_CLASE();
}
```

### 13.2 SerializeField fields (REFLECT_* macros)

Declare them between `REFLECT_INICIO(<Class>)` and `REFLECT_FIN` (they can be in
the `public` or `private` area; the macro opens `public`). Supported types:

| Macro | Field type | Example |
|---|---|---|
| `REFLECT_CAMPO(nombre)` | `int`, `float`, `double`, `bool`, `std::string`, `vec3` | `int vidas = 3;` |
| `REFLECT_CAMPO(objetivo)` | `GameObject*` | reference assigned by dragging an object from the hierarchy |
| `REFLECT_COMPONENTE(hud, "InterfaceComponent")` | `T*` of a component | reference to a component of another object; assigned by dragging the component from its inspector. The type is written as text (`"InterfaceComponent"` for the web interface or `"Canvas"` for the native one) |
| `REFLECT_ARRAY(puntos)` | `std::vector<T>` of primitives / `vec3` / `std::vector<GameObject*>` | `std::vector<float> ratios;` |
| `REFLECT_GRUPO(misil)` | nested struct with its own `REFLECT_*` block | `Misil misil;` |
| `REFLECT_GRUPOS(oleadas)` | `std::vector<S>` of reflected structs | `std::vector<Oleada> oleadas;` |

Example with every case:

```cpp
struct Oleada {
    int conteo = 1;
    float espaciado = 0.5f;

    REFLECT_INICIO(Oleada)
        REFLECT_CAMPO(conteo)
        REFLECT_CAMPO(espaciado)
    REFLECT_FIN
};

class FUNSHI_NOMBRE_CLASE : public IScriptBehaviour {
public:
    int vidas = 3;
    float velocidad = 5.0f;
    bool activo = true;
    std::string nombre = "jugador";
    vec3 direccion = { 0.0f, 1.0f, 0.0f };  // Float x3 en el inspector
    std::vector<float> puntos;
    std::vector<std::string> tags;
    Oleada primera;
    std::vector<Oleada> oleadas;
    GameObject* objetivo = nullptr;             // dropdown de objetos
    std::vector<GameObject*> enemigos;          // multi-seleccion

    REFLECT_INICIO(FUNSHI_NOMBRE_CLASE)
        REFLECT_CAMPO(vidas)
        REFLECT_CAMPO(velocidad)
        REFLECT_CAMPO(activo)
        REFLECT_CAMPO(nombre)
        REFLECT_CAMPO(direccion)
        REFLECT_ARRAY(puntos)
        REFLECT_ARRAY(tags)
        REFLECT_GRUPO(primera)
        REFLECT_GRUPOS(oleadas)
        REFLECT_CAMPO(objetivo)
        REFLECT_CAMPO(enemigos)
    REFLECT_FIN

    void onStart(GameObject* owner) override { (void)owner; }
    void onUpdate(GameObject* owner, float d) override { (void)owner; (void)d; }
    void onStop(GameObject* owner) override { (void)owner; }

    std::vector<::ReflejoScripts::DefCampo>
    camposReflejados() const override { return reflexion(); }
};
```

Notes:
- `GameObject*` references are assigned by dragging an object from the
  hierarchy onto the inspector field. They are serialized by the object's
  **name** (not by pointer), survive hot reload and can be cleared with `x`.
- To assign a camera, drag the object that holds its `CameraComponent`; the
  field receives that object's `GameObject*`.
- The editor shows each field with its widget (InputFloat, Checkbox, InputText,
  ColorEdit for `vec3` when it applies and a drag & drop target for references).
- If the inspector shows "No SerializeField fields", check that the `REFLECT_*`
  block is inside the class and that `camposReflejados()` returns
  `reflexion()`.

### 13.3 Access to the GameObject: the `api` table

The engine injects into every instance the `MotorScript::ApiScriptGameObject`
table (through `conectarApi`, which the backend calls when it creates the
behavior). Scripts use it as `this->api->...` and **must check `if (api)`**
before using it.

**APPEND-ONLY versioning:** new members are always added at the end of the
struct, without reordering or changing types. The `version` field (at the end)
allows guards:
`if (api->version >= 2) { float y = api->rotacionEjeY(owner); }`.
Binary compatibility between engine versions is not promised: when the API or
the runtime changes, the cache invalidates the artifacts and recompiles the
scripts against the current version.

| Function | Version | Signature | Description |
|---|---|---|---|
| `api->nombre(owner)` | 1 | `const char* (const void*)` | name of the object |
| `api->posicionX/Y/Z(owner)` | 1 | `float (const void*)` | local position per axis |
| `api->fijarPosicion(owner,x,y,z)` | 1 | `void (void*, float, float, float)` | sets the local position |
| `api->fijarEscala(owner,x,y,z)` | 1 | `void (void*, float, float, float)` | sets the scale |
| `api->fijarRotacionEjes(owner,ang,x,y,z)` | 1 | `void (void*, float, float, float, float)` | rotates `ang` rad around the `(x,y,z)` axis |
| `api->imprimirConsola("texto")` | 1 | `void (const char*)` | log to the editor console |
| `api->rotacionAngulo(owner)` | 2 | `float (const void*)` | rotation angle (radians) |
| `api->rotacionEjeX/Y/Z(owner)` | 2 | `float (const void*)` | rotation axis per component |
| `api->escalaX/Y/Z(owner)` | 2 | `float (const void*)` | scale per axis |
| `api->fijarVelocidadHorizontal(owner,x,z)` | 3 | `bool (void*, float, float)` | sets the `RigidBody`'s horizontal world velocity; `false` if there is no body |
| `api->saltar(owner,velocidad)` | 3 | `bool (void*, float)` | jumps with the `RigidBody` if it is grounded; `false` if it is in the air or there is no body |
| `api->etiqueta(owner)` | 4 | `const char* (const void*)` | returns the object's tag |
| `api->tieneEtiqueta(owner,tag)` | 4 | `bool (const void*, const char*)` | compares the object's tag |
| `api->objetoDeCollider(collider)` | 4 | `void* (const void*)` | returns the GameObject that owns the collider; `nullptr` if it has no owner |
| `api->masa(owner)` | 5 | `float (const void*)` | mass of the `RigidBody`; `0` if there is no body |
| `api->fijarMasa(owner,masa)` | 5 | `bool (void*, float)` | sets the mass (`0` = static); `false` if there is no body |
| `api->usaGravedad(owner)` | 5 | `bool (const void*)` | whether the body responds to gravity |
| `api->fijarUsoGravedad(owner,usar)` | 5 | `bool (void*, bool)` | turns gravity on or off per body; `false` if there is no body |
| `api->escalaGravedad(owner)` | 5 | `float (const void*)` | factor applied to the global gravity; `0` if there is no body |
| `api->fijarEscalaGravedad(owner,escala)` | 5 | `bool (void*, float)` | sets the factor (`1` = same, `0` = floats); `false` if there is no body or it is not finite |
| `api->friccion(owner)` | 5 | `float (const void*)` | contact friction; `0` if there is no body |
| `api->fijarFriccion(owner,friccion)` | 5 | `bool (void*, float)` | sets the friction (`0` = slides); `false` if there is no body or it is negative |
| `api->posicionCongelada(owner,eje)` | 5 | `bool (const void*, int)` | position freeze on the axis (`0` = X, `1` = Y, `2` = Z) |
| `api->fijarFreezePosicion(owner,x,y,z)` | 5 | `bool (void*, bool, bool, bool)` | freezes the position per axis; `false` if there is no body |
| `api->rotacionCongelada(owner,eje)` | 5 | `bool (const void*, int)` | rotation freeze on the axis |
| `api->fijarFreezeRotacion(owner,x,y,z)` | 5 | `bool (void*, bool, bool, bool)` | freezes the rotation per axis; `false` if there is no body |

Tags are dynamic strings, not an `enum`: they can be assigned from the
Inspector and the engine records the values used so it can offer them on other
objects. Objects of saved scenes keep their tag; scenes older than this field
load as `Untagged`.

Scripts receive contact changes in `onCollisionEnter`, `onCollisionStay` and
`onCollisionExit`, with their own `GameObject`, their own collider and the
other collider. The other collider lets you get its owner with
`api->objetoDeCollider(otro)` and check its tag. Java has the equivalent
callbacks `colisionInicio`, `colisionPersistencia` and `colisionFin`; their
colliders are received as `long` handles.

```cpp
void onCollisionEnter(GameObject*, Collider*, Collider* otro) override {
    if (!api || api->version < 4) return;
    void* objetoSuelo = api->objetoDeCollider(otro);
    if (api->tieneEtiqueta(objetoSuelo, "suelo"))
        sobreSuelo = true;
}
```

Bullet's internal gravity plane is not a GameObject and has no `Collider` or
tag. To detect `"suelo"` from scripts, the floor must be a scene object with a
collider and a static RigidBody (mass `0`), tagged `"suelo"`. Jumping also
requires the player's RigidBody to be grounded.

Combined usage example:

```cpp
void onUpdate(GameObject* owner, float deltaTime) override {
    if (!api) return;
    float x = api->posicionX(owner);
    api->fijarPosicion(owner, x + velocidad * deltaTime,
                       api->posicionY(owner), api->posicionZ(owner));
    if (api->version >= 2) {
        // Leer la rotacion actual y girar un poco mas cada frame:
        float ang = api->rotacionAngulo(owner);
        api->fijarRotacionEjes(owner, ang + 0.5f * deltaTime,
                               0.0f, 1.0f, 0.0f);
    }
    if (x > 10.0f) api->imprimirConsola("llego al limite");
}
```

### 13.4 Scene services: the `servicios` table (v9)

Besides `api`, `IScriptBehaviour` exposes `this->servicios`: access to the
engine services that **do not belong to the object** but to the scene (audio,
object lookup and keyboard). GameScene injects it when the simulation starts,
before the first `onStart`. When the simulation ends, the services remain
available during `onStop`; after that, sounds started from scripts and the
components' `AudioSource` are stopped, and the table is disconnected.
Outside a simulation the functions are tolerant no-ops: they return
`false`/`nullptr`/`-1`, without blocking.
Same APPEND-ONLY convention with `servicios->version` at the end.

| Function | Signature | Description |
|---|---|---|
| `servicios->reproducirSonido(ruta, vol, loop)` | `int (const char*, float, bool)` | plays the audio file at the **path** (relative to `src<project>/` or absolute); returns a handle >= 0, or -1 if the file does not exist |
| `servicios->detenerSonido(handle)` | `void (int)` | stops the handle's playback |
| `servicios->objetoPorNombre("Enemigo")` | `void* (const char*)` | finds a GameObject by name in the scene; `nullptr` if it does not exist. The pointer is valid while the object lives |
| `servicios->objetoPorId(7)` (v3) | `void* (int)` | finds a GameObject by scene id; `nullptr` if it does not exist |
| `servicios->objetoPorEtiqueta("suelo")` (v3) | `void* (const char*)` | finds the first GameObject with that tag; `nullptr` if none has it. Useful for optional references (e.g. a controller's camera) |
| `servicios->teclaSostiene("W")` | `bool (const char*)` | key held down |
| `servicios->teclaPresionada("SPACE")` | `bool (const char*)` | key pressed this frame (edge press) |
| `servicios->teclaSoltada("F")` | `bool (const char*)` | key released this frame (edge release) |
| `servicios->deltaMouseX()` | `float ()` | horizontal mouse movement in pixels in the current frame |
| `servicios->deltaMouseY()` | `float ()` | vertical mouse movement in pixels in the current frame |
| `servicios->fijarGravedadGlobal(x,y,z)` (v4) | `void (float, float, float)` | sets the physics world's gravity; each body receives it scaled by its factor |
| `servicios->gravedadGlobalX/Y/Z()` (v4) | `float ()` | global gravity per axis |
| `servicios->crearObjeto("Enemigo",padre)` (v4) | `void* (const char*, void*)` | creates an empty object as a child of `padre` (`nullptr` = root). It returns the pointer right away so you can configure it, but it enters the scene at the end of the frame; it is valid while the object lives |
| `servicios->destruirObjeto(obj)` (v4) | `bool (void*)` | marks it for deletion at the end of the frame (safe even on itself); `false` if it does not exist |
| `servicios->clonarObjeto(orig,padre)` (v4) | `void* (const void*, void*)` | deep copy (components included) as a child of `padre`; same deferred validity as creating. Copied scripts compile on demand |
| `servicios->agregarColliderEsfera(obj,radio)` (v4) | `bool (void*, float)` | adds a sphere collider; `false` if it already has one or the radius is not valid |
| `servicios->agregarColliderCubo(obj,radio)` (v4) | `bool (void*, float)` | adds a cube collider; same conditions |
| `servicios->agregarRigidBody(obj,masa)` (v4) | `bool (void*, float)` | adds a body with mass; `false` if there is no collider or it already has a body |
| `servicios->instanciarPrefab("Enemigo",padre)` (v5) | `void* (const char*, void*)` | instantiates a prefab by name as a child of `padre` (`nullptr` = root). Returns the instance's root (valid at the end of the frame). |
| `servicios->listarPrefabs()` (v5) | `const char** ()` | lists the names of the available prefabs; array terminated by `nullptr`. |
| `servicios->interfazDeObjeto("HUD")` (v6) | `void* (const char*)` | handle of the web interface (HUD) of the object with that name, or `nullptr` if it does not exist or has no `InterfaceComponent`. The handle is opaque: it identifies the component |
| `servicios->interfazActiva(iface)` (v6) | `bool (const void*)` | visibility state of the interface |
| `servicios->interfazEstablecerActiva(iface,activa)` (v6) | `void (void*, bool)` | shows/hides the interface |
| `servicios->interfazEstablecerEstado(iface,json)` (v6) | `bool (void*, const char*)` | replaces the state tree the engine hands to the interface; `false` if the text is not a valid JSON object |
| `servicios->interfazEstablecerValor(iface,ruta,valorJson)` (v6) | `bool (void*, const char*, const char*)` | sets a value at the path (JSON Pointer, e.g. `"/jugador/vida"`; it is accepted without the leading slash), creating the intermediate objects; `valorJson` is a JSON literal of any type |
| `servicios->interfazValor(iface,ruta)` (v6) | `const char* (void*, const char*)` | value the interface returned to the engine at that path, as JSON text, or `nullptr` if it does not exist |
| `servicios->reproducirMusica(ruta,vol,fundido)` (v8) | `bool (const char*, float, float)` | plays a music track by **path** (relative to `src<project>/` or absolute); `false` if the file does not exist. If the track is not in the `Musica` component's list, it plays on its own |
| `servicios->detenerMusica(fundido)` (v8) | `void (float)` | stops the music (with an optional fade-out) |
| `servicios->volumenMusica(vol)` (v8) | `void (float)` | volume of the music bus (all tracks together, 0 to 1) |
| `servicios->interfazNativaDeObjeto(nombre)` (v9) | `void* (const char*)` | handle of the **native** interface (HUD drawn by the engine) of the object with that name, or `nullptr` if it does not exist or is not inside a `Canvas`. The handle is opaque: it identifies the Canvas object |
| `servicios->interfazNativaVisible(iface)` (v9) | `bool (const void*)` | whether the native interface is active (visible) |
| `servicios->interfazNativaEstablecerVisible(iface,visible)` (v9) | `void (void*, bool)` | shows or hides the native interface |
| `servicios->interfazNativaEstablecerTexto(iface,id,texto)` (v9) | `bool (void*, const char*, const char*)` | changes the text of the widget with that identifier; `false` if no widget has that identifier |
| `servicios->interfazNativaEstablecerVisibleWidget(iface,id,visible)` (v9) | `bool (void*, const char*, bool)` | shows or hides a widget; `false` if no widget has that identifier |
| `servicios->interfazNativaBotonPulsado(iface,id)` (v9) | `bool (void*, const char*)` | whether that button was clicked in the current frame (press edge) |
| `servicios->fijarEfectoPantalla(ruta,intensidad,segundos)` (v28) | `bool (const char*, float, float)` | path of a project `.frag`/`.glsl`, intensity 0..1 and seconds to get there (0 = at once); `false` if there is no simulation or the path is not a shader (section 22) |
| `servicios->efectoPantalla(ruta)` (v28) | `float (const char*)` | current intensity of the effect (0 if it is off) |
| `servicios->fijarParametroEfectoPantalla(ruta,indice,valor)` (v28) | `bool (const char*, int, float)` | sets `uParametros[indice]` (0 to 3) of the effect; it is kept even if the effect is not on yet |
| `servicios->quitarEfectosPantalla()` (v28) | `void ()` | turns off all script effects |
| `servicios->raycastCapas(ox,oy,oz,dx,dy,dz,alcance,mascara,...)` (v29) | `bool (float×7, unsigned, float*×7, void**)` | like `raycast`, but only against the layers in the mask (bit 0 = layer 0) |
| `servicios->mascaraDeCapa(nombre)` (v29) | `unsigned (const char*)` | bit of the layer with that name (0 if it does not exist) |
| `servicios->cuerpoDormido(objeto)` / `despertarCuerpo(objeto)` (v29) | `bool (const void*)` / `bool (void*)` | whether the RigidBody is at rest / wakes it up (`false` without a RigidBody) |
| `servicios->calidadPerfil()` / `calidadFijarPerfil(perfil)` (v29) | `const char* ()` / `bool (const char*)` | current quality profile (`"bajo"`, `"medio"`, `"alto"`, `"personalizado"`) / applies one in memory only |

Mouse deltas accumulate during the frame and are reset when moving on to the
next one. They are captured in Game and when the cursor is locked during Debug;
the first position after the simulation starts only sets the origin and does
not produce a jump.

Keys use GLFW key names without the `GLFW_KEY_` prefix:
`"A"`..`"Z"`, `"D0"`..`"D9"`, `"F1"`..`"F12"`, `"SPACE"`, `"ENTER"`, `"TAB"`,
`"ESCAPE"`, `"LEFT_SHIFT"`, `"RIGHT_SHIFT"`, `"LEFT_CONTROL"`, `"UP"`,
`"DOWN"`, `"LEFT"`, `"RIGHT"`, among others. Letters are uppercase.

Example: keyboard control + sound + object lookup:

```cpp
void onUpdate(GameObject* owner, float deltaTime) override {
    if (!api || !servicios) return;

    // Movimiento con teclado (A/D + flechas):
    float dx = 0;
    if (servicios->teclaSostiene("A") || servicios->teclaSostiene("LEFT"))
        dx -= velocidad * deltaTime;
    if (servicios->teclaSostiene("D") || servicios->teclaSostiene("RIGHT"))
        dx += velocidad * deltaTime;
    api->fijarPosicion(owner, api->posicionX(owner) + dx,
                       api->posicionY(owner), api->posicionZ(owner));

    // Efecto de sonido al disparar (una sola vez por pulsacion):
    if (servicios->teclaPresionada("SPACE"))
        servicios->reproducirSonido("sonidos/disparo.wav", 0.8f, false);

    // Alcanzar otro objeto por nombre (o usar el campo GameObject*
    // expuesto en el inspector, que es lo recomendado):
    void* meta = servicios->objetoPorNombre("Meta");
    if (meta) api->imprimirConsola("meta encontrada");
}
```

> **Modularity notes:** the `servicios` table is separate from `api` on
> purpose: audio/lookup/keyboard are scene services, not object services, and
> they are injected as opaque pointers (`AudioEngine*`, `SceneRegistry*`,
> `InputScripts*`) that the scripts module wraps without knowing their headers.
> Java uses the equivalent static functions of `Nativo`, described in section 15.

### 13.5 C++ backend notes

- The source is compiled to `.so` (Linux), `.dll` (Windows) or `.dylib` (macOS).
  The set of flags is decided by the **compiler family**, not by the operating
  system: MSVC (`cl.exe`) receives
  `/nologo /LD /std:c++17 /O2 /MD /EHsc` and GCC/Clang (`g++`, `c++`, `clang++`,
  MinGW on Windows included) receives `-std=c++17 -shared -fPIC -O2`; in both
  cases `-DFUNSHI_NOMBRE_CLASE=<ClassName>` is added.
- **Shared C++ runtime (Windows/MSVC):** the script's `.dll` is compiled with
  the **same dynamic CRT as the engine** (`/MD` in Release, `/MDd` in Debug)
  and with `/EHsc`. It is not a style preference: `SerializeField` fields cross
  the `.dll` boundary with `std::string`, `std::vector` and `std::function`, so
  memory is allocated in one module and freed in the other. Compiling the script
  with the static CRT (`/MT`) gives the `.dll` its own heap, and freeing memory
  on the other side corrupts the heap: the engine dies when assigning the
  script, with no log or backtrace. The engine's runtime is declared in
  `CMakeLists.txt` (`CMAKE_MSVC_RUNTIME_LIBRARY`) and reaches the script as
  `FUNSHI_CXX_RUNTIME_FLAG`; the artifact cache includes that contract and the
  script runtime version, so changing the flags or the API recompiles the
  binaries by itself (there is no need to delete
  `%TEMP%/funshi_scripts` by hand).
- The script's `.so` **does not link against the engine**: all access goes
  through the `api` table of function pointers. Do not include engine headers
  beyond `IScriptBehaviour.h`; in particular avoid dragging in Bullet/Assimp
  (optional: use `<cmath>`, `<string>`, `<vector>` and the rest of the STL).
- The compiled class is called `FUNSHI_<ClassName>`: the same template
  (`FUNSHI_NOMBRE_CLASE`) compiles for any `<ClassName>.cpp`.
- The cache of compiled artifacts and the compiler path are shown in the
  Log tab of the Console.
- **Windows:** the engine invokes `cl.exe` through `vcvars64.bat` of the same
  MSVC toolset, because `cl.exe` resolves the CRT headers (`<cstddef>`
  included) and the libraries through `INCLUDE`/`LIB`. With this the editor
  works the same whether it is launched from Explorer or from Visual Studio.
  The toolset is looked up in this order: the one deduced from the compiler path
  (a development build, where that path belongs to this machine) and, if there
  is none, the one the user has installed in their Visual Studio folders, so the
  installed package compiles C++ scripts without touching anything. With Visual
  Studio present, plain `cl` is used (the environment itself resolves the
  name), so the engine is not tied to the installed version. If the configured
  compiler is MinGW/g++ (`FUNSHI_CXX`, or the one baked in by the build), the
  GCC flags are emitted: that path also works and does not need `cl.exe` in the
  environment. Java scripts do not have this requirement (javac is invoked by
  absolute path).
- **Which compiler is used:** first the `FUNSHI_CXX` environment variable if it
  is set, which always wins; then the compiler this engine was built with, but
  only if that path exists on this machine (in the installed package it does
  not, because it is the path of the machine that published it); otherwise,
  `cl` on Windows with Visual Studio installed or `g++` on Linux, macOS and
  Windows with MinGW. The final path is shown in the Log tab of the Console. If
  `FUNSHI_CXX` points to something that does not exist, the engine reports it in
  the log and uses it as is.
- **Factory export on Windows/MSVC:** the `FUNSHI_CREAR_COMPORTAMIENTO`
  function has to be declared with `FUNSHI_COMPORTAMIENTO_EXPORT` (that is how
  the editor generates it). In MSVC a bare `extern "C"` **is not exported by
  itself**: the `.dll` compiles, but `GetProcAddress` does not find it. For
  scripts written with the old template (without the macro), the engine also
  requests the export at link time (`/EXPORT:`), so they keep working; `.dll`
  files compiled before that change simply recompile by themselves. On
  MinGW/Linux/macOS the macro is empty because symbols are exported by default
  there.

---

## 15. Java scripting (JNI)

It requires the engine to have been built with the JDK available
(`FUNSHI_JAVA=ON`); the Log tab of the Console shows `javac`, `libjvm` and whether
support is enabled.

At runtime a **JDK** (not a JRE) is needed, because the engine compiles the
project's `.java` with `javac` before loading it into the JVM. The engine finds
it by itself, in this order:

1. `FUNSHI_LIBJVM` (explicit path to the JVM library).
2. A `jre/` next to the executable (reserved for bundling a runtime).
3. `JAVA_HOME` (`<JAVA_HOME>/bin/server/jvm.dll` on Windows,
   `<JAVA_HOME>/lib/server/libjvm.so` on Linux and macOS).
4. The path the binary was built with, which only exists if the game runs on
   the same machine where it was built.
5. The usual installations: the Windows registry (`JavaSoft\JDK`,
   `JavaSoft\Java Development Kit`, `Eclipse Adoptium\JDK`) and the folders
   `Program Files\{Java,Eclipse Adoptium,Microsoft,Amazon Corretto,Zulu}`, or
   `/usr/lib/jvm` on Linux.

`javac` is looked up in the **same** root as the JVM, so the `.java` is always
compiled with the same JDK that later runs it; this matters because a `javac`
from another version produces a `.class` its JVM rejects. If that root has no
`javac` (it is a JRE), the engine does **not** look for another one: the
already compiled `.class` files keep loading, and when compiling it warns that a
JDK, not a JRE, is needed. The compiler can be forced with the `JAVAC` variable
(and the JVM library with `FUNSHI_LIBJVM`; if both are given, the root of
`FUNSHI_LIBJVM` is the one that decides the pairing).

When a class does not load, the message says **why**: the exception the JVM
threw (`motivo:`), the cache folder, where the classes were looked for and with
which `javac` and `libjvm`. With that you can tell at a glance between "the
`.java` did not compile", "the class does not exist" and "the `.class` is from
another Java version".

The Windows installer (`FunshiEngineGL_setup.iss`) checks for a JDK before
installing —it requires `bin\server\jvm.dll` **and** `bin\javac.exe`, both of
them, which is the same the engine needs— and, if it does not find one, offers
to download and install Temurin JDK 17. The Linux package (Qt IFW) cannot chain
installers, so it states the requirement in its description: on most distros
the JDK is already installed.

### 15.1 Template generated by the editor

```java
// El nombre de la clase debe coincidir con el del archivo (MiScript.java).
public class MiScript implements Comportamiento {
    // Campos publicos = SerializeField editables en el inspector:
    public float velocidad = 5.0f;

    @Override
    public void iniciar(long objeto) {}

    @Override
    public void actualizar(long objeto, double deltaTime) {}

    @Override
    public void detener(long objeto) {}
}
```

### 15.2 Engine API and services in Java

Java has access to the same object operations and scene services as C++. The
object received as `long` is an opaque handle: it is passed to the methods that
operate on a GameObject and is neither interpreted nor modified by the script.
The positions read or set by `Nativo.posicionX/Y/Z` and `Nativo.fijarPosicion`
are **local** to the object's transform.

| Operation | Java methods |
|---|---|
| Name and local transform | `Nativo.nombre`, `posicionX/Y/Z`, `fijarPosicion`, `fijarEscala`, `fijarRotacion` |
| Rotation and scale getters | `Nativo.rotacionAngulo`, `rotacionEjeX/Y/Z`, `escalaX/Y/Z` |
| Physics movement | `Nativo.fijarVelocidadHorizontal`, `Nativo.saltar` |
| Physics properties | `Nativo.masa`, `fijarMasa`, `usaGravedad`, `fijarUsoGravedad`, `escalaGravedad`, `fijarEscalaGravedad`, `friccion`, `fijarFriccion`, `posicionCongelada`, `fijarFreezePosicion`, `rotacionCongelada`, `fijarFreezeRotacion` |
| Tags and colliders | `Nativo.etiqueta`, `tieneEtiqueta`, `objetoDeCollider` |
| Contacts | `colisionInicio`, `colisionPersistencia`, `colisionFin` |
| Console | `Nativo.imprimir` |
| Script audio | `Nativo.reproducirSonido(ruta, volumen, bucle)`, `Nativo.detenerSonido(handle)` |
| Music | `Nativo.reproducirMusica(ruta, volumen, fundido)`, `Nativo.detenerMusica(fundido)`, `Nativo.volumenMusica(volumen)` |
| Object lookup | `Nativo.objetoPorNombre(nombre)`, `Nativo.objetoPorId(id)`, `Nativo.objetoPorEtiqueta(etiqueta)`; they return `0` if it does not exist |
| Global gravity | `Nativo.fijarGravedadGlobal(x, y, z)`, `Nativo.gravedadGlobalX/Y/Z` |
| Object management | `Nativo.crearObjeto(nombre, padre)`, `Nativo.destruirObjeto(objeto)`, `Nativo.clonarObjeto(original, padre)`, `Nativo.agregarColliderEsfera/cubo(objeto, radio)`, `Nativo.agregarRigidBody(objeto, masa)` |
| Prefabs | `Nativo.instanciarPrefab(nombre, padre)`, `Nativo.listarPrefabs()` (returns `String[]`) |
| Web interfaces (HUD) | `Nativo.interfazDeObjeto(nombre)` (opaque handle, `0` if it does not exist), `Nativo.interfazActiva(iface)`, `Nativo.interfazEstablecerActiva(iface, activa)`, `Nativo.interfazEstablecerEstado(iface, json)`, `Nativo.interfazEstablecerValor(iface, ruta, valorJson)`, `Nativo.interfazValor(iface, ruta)` (JSON text or `null`) |
| Native interface (engine HUD) | `Nativo.interfazNativaDeObjeto(nombre)` (opaque handle, `0` if it does not exist), `Nativo.interfazNativaVisible(iface)`, `Nativo.interfazNativaEstablecerVisible(iface, visible)`, `Nativo.interfazNativaEstablecerTexto(iface, id, texto)`, `Nativo.interfazNativaEstablecerVisibleWidget(iface, id, visible)`, `Nativo.interfazNativaBotonPulsado(iface, id)` (`true` if that button was clicked in this frame) |
| Screen effects (v28) | `Nativo.fijarEfectoPantalla(ruta, intensidad, segundos)` (shader path, intensity and seconds; see section 22), `Nativo.efectoPantalla(ruta)`, `Nativo.fijarParametroEfectoPantalla(ruta, indice, valor)`, `Nativo.quitarEfectosPantalla()` |
| Layers, rest and quality (v29) | `Nativo.raycastCapas(ox, oy, oz, dx, dy, dz, alcance, mascara)` (distance or `-1`), `Nativo.mascaraDeCapa(nombre)`, `Nativo.cuerpoDormido(objeto)`, `Nativo.despertarCuerpo(objeto)`, `Nativo.calidadPerfil()`, `Nativo.calidadFijarPerfil(perfil)`; fixed step with `Eventos.alPasoFijo(s -> ...)` |
| Keyboard | `Nativo.teclaSostiene`, `teclaPresionada`, `teclaSoltada` |
| Mouse | `Nativo.deltaMouseX`, `Nativo.deltaMouseY` (pixels per frame) |

The handle returned by `objetoPorNombre`, `objetoPorId` or `objetoPorEtiqueta`
can be passed to the getters and setters of `Nativo`. A `public long` field of
the behavior is a GameObject reference: in the inspector it is assigned by drag
& drop and on disk it is saved by name, just like `GameObject*` in C++. Key
names use the same GLFW strings as C++, including the digits `D0`..`D9`. The
services tolerate not being connected; during `detener` they are still
connected, and sounds started by scripts are stopped when the simulation ends,
without stopping the components' own sounds before running `detener`.

```java
@Override
public void actualizar(long objeto, double deltaTime) {
    if (Nativo.teclaPresionada("SPACE")) {
        int sonido = Nativo.reproducirSonido("sonidos/disparo.wav", 0.8f, false);
        Nativo.detenerSonido(sonido);
    }
    long meta = Nativo.objetoPorNombre("Meta");
    if (meta != 0) {
        float x = Nativo.posicionX(meta);
        Nativo.fijarPosicion(objeto, x, Nativo.posicionY(objeto),
                             Nativo.posicionZ(objeto));
    }
}
```

### 15.3 Differences from C++

- The cycle is `iniciar` / `actualizar` / `detener`, and they receive the object
  as a `long` (native handle), not as a `GameObject*`.
- Contact callbacks receive the handles of the object and of both colliders;
  `Nativo.objetoDeCollider` resolves the owner of the other collider.
- The behavior's `public` fields are automatic SerializeFields; no macros are
  used.
- Engine operations are called as static methods of `Nativo`; in C++ they are
  accessed through the `api` and `servicios` tables.
- Each load uses a new classloader (child-first: it only delegates `Nativo`,
  `Comportamiento` and JDK classes to the parent), which allows hot reload
  without restarting the JVM.
- Useful for quick prototyping; for performance, prefer C++.

---

## 16. Hot reload and debugging

- **C++:** saving the `.cpp` during the simulation recompiles; the editor
  compares the source's mtime with that of the loaded artifact. SerializeField
  values are extracted before unloading and re-injected by field name when it
  finishes, so reordering fields in the source does not lose values.
- **Several objects on the same script:** if two objects point to the same
  `.cpp` (or the same `.java`), it is only compiled once: the second component
  uses the artifact that is already up to date instead of compiling it again,
  which on Windows would mean rewriting a loaded `.dll` (and the system refuses
  that).
- **Java:** the same, with the child-first classloader; the JVM is reused.
- **Log tab of the Console:** for each script it shows the name, ok/error and the message
  (build errors included), plus the detected toolchain.
- **C++ and Java load/build errors** appear in the Log tab of the Console and are
  published to the shared structured log. The component's contextual message
  keeps its source's error; fix it and load the script again.
- If a script callback throws an exception at run time, the engine keeps the
  details in the component's state, publishes it as `SCRIPT_CALLBACK_FAILED`
  and stops invoking that behavior until it is reloaded. The rest of the scene
  keeps running.
- When the application closes, behaviors are unloaded without firing `onStop`;
  the backends (the JVM included) are shut down afterwards.

### Text and script editor

Double-clicking a text or script file in the browser (`.txt`, `.md`, `.json`,
`.cpp`, `.h`, `.java`, `.html`, `.css`, `.js`, `.glsl`, `.vert`, `.frag`,
`.xml`, `.csv`, `.ini`, `.yml`, `.lua`...) opens it in the **Text editor**
window (also in **Windows → Text editor**). Other files still open with the
system application.

- One tab per file, with syntax highlighting for C/C++/Java/JS, GLSL and Lua.
- **Ctrl+S** with the window focused saves the active tab (besides the usual
  project save). Saving is atomic: an interruption halfway does not truncate
  the file.
- A tab with unsaved changes is marked; closing it asks **Save / Discard /
  Cancel**.
- If another program changes the file, the tab reloads by itself; if you had
  unsaved changes, it warns you and offers **Reload** or **Ignore**.
- Ctrl+Z / Ctrl+Y inside the editor undo and redo the text (not the scene).

---

## 17. Built-in terminal

The **Terminal** tab of the **Console** window opens a system shell inside the
editor. By default the Console is docked in the bottom area, and it can also be
shown or hidden from **Windows → Console**; its other tab, **Log**, holds the external
tools, the scene's scripts and the diagnostics log. Its working directory is the root of the active project; switching
projects closes the previous session.
Hiding the panel keeps the session running.

Select a shell in the panel's menu and press **Start**. Click on the terminal
area and type directly; **Enter** runs the command, **Ctrl+C** sends the
interrupt signal, and the arrows, **Tab**, **Backspace**, **Delete**, **Home**,
**End** and **Escape** are sent as terminal keys.
The **Interrupt** button also sends Ctrl+C; **Close session** ends the shell
and its associated processes; whatever output the shell manages to emit while
closing is still shown in the panel, and the session starts with a grid the
actual size of the panel.

On Windows you can choose `cmd.exe`, Windows PowerShell (`powershell.exe`) or
PowerShell (`pwsh.exe`, if installed). On Linux you can choose Bash, `sh` or
Zsh (if installed). Windows requires ConPTY, available since Windows 10
version 1809 ([official CreatePseudoConsole requirement](https://learn.microsoft.com/en-us/windows/console/createpseudoconsole)).

The panel keeps a grid of cells and handles UTF-8, cursor movement, erasing and
screen scrolling, 16-entry ANSI colors, cursor visibility and the alternate
screen. The terminal answers status and cursor position queries. The emulation
covers commonly used VT sequences; it does not implement extensions such as
true-color/256 colors, mouse, clipboard or every convention of each emulator.
Some TUI applications may need features the panel does not offer yet.

---

## 18. Editor mods (.fmod)

A **mod** is a package that extends the editor: it adds panels and tools that
the engine does not ship with. Mods apply **only to the editor**; exported
games do not carry mods.

### 18.1 Mod folders

The engine reads two folders, and both are optional:

- `<dataRoot>/Mods/` — **global** mods, available to any project. The folder
  is created when the editor starts.
- `<project>/Mods/` — mods of the **active project**; they are read only while
  that project is open. The folder is created when the project is created.

Both are scanned when the editor starts. The result is reported in the
status/log panel: a summary per scope (`mods de motor encontrados: N` and `mods
de proyecto encontrados: M`, each one only if there is at least one) and, for
each rejected package, the mod's name and the reason.

Then the valid packages are **loaded**: their binary is extracted to the cache
(`<dataRoot>/cache/mods/<mod id>/`) and opened, and the mod receives its
initialization. Loading is reported separately, because a package can be valid
while its binary is not: `mods nativos cargados: N` says how many stayed in
memory, and each mod that could not be loaded appears with its reason (`mod no
cargado: ...`). When the editor exits, mods are shut down in reverse load order
and their binaries are closed.

### 18.2 Installation

Installation is **manual**: copy or drag the `.fmod` file into the appropriate
mods folder. The engine does not download anything from the network.

### 18.3 Package format

A `.fmod` is a **ZIP** file with its own extension (it can be opened with any
ZIP tool). The file name is free; the only source of truth is the manifest.
The package contains:

```
autor.mimod_1.0.0.fmod
├── ManifiestoMod.json       ← obligatorio, en la raíz del ZIP
├── icono.png                ← opcional
└── bin/                     ← el binario del mod (.dll en Windows, .so en Linux)
```

Extraction rejects paths that escape the destination folder (`..` or absolute
paths): a package cannot write outside its cache.

### 18.4 Manifest

`ManifiestoMod.json` declares the mod's identity and what it can coexist with:

```json
{
  "esquemaVersion": 1,
  "id": "Autor.Nombre",
  "nombre": "Nombre visible",
  "descripcion": "Qué hace el mod",
  "autor": "Autor",
  "version": "1.0.0",
  "licencia": "MIT",
  "icono": "icono.png",
  "tipo": "nativo",
  "versionMotor": ">=1.0.0 <2.0.0",
  "puntoEntrada": "bin/mod.dll",
  "dependencias": [
    { "id": "Autor.Otro", "versionMin": "1.2.0", "requerida": true, "orden": "antes" }
  ],
  "conflictos": ["Autor.Incompatible"]
}
```

- `id` is stable, with the `Author.Name` format. The same `id` **twice** (in
  the same folder, or between the global and the project folder) is an error:
  every instance with that id is rejected.
- `version` and `versionMin` use `X.Y.Z`. `versionMotor` is a range against the
  engine version (`>=1.0.0 <2.0.0`), so incompatible binaries are not loaded.
- `tipo` only accepts `"nativo"` in v1. `"contenido"` is reserved for the
  future.
- A dependency's `orden` is `antes`, `despues` or `ninguno`: mods are loaded in
  topological order and a cycle between dependencies is rejected.
- `icono`, `dependencias` and `conflictos` are optional.
- `puntoEntrada` is the path of the binary **inside the package**. It is a
  single string: the package carries one binary per platform, so a `.fmod` is
  built for the system it is installed on.

### 18.5 The mod API

A native mod is a shared library (`.dll` on Windows, `.so` on Linux) that
exports an entry function:

```cpp
extern "C" FUNSHI_MOD_EXPORT int funshi_mod_api(FunshiMods::IMod** salida);
```

It returns the API version it was compiled with, or `0` if it cannot work with
the engine; the engine rejects the ones that declare an API version later than
the one it offers. The mod interface is a table of function pointers (`init`,
`update`, `dibujar`, `shutdown`, `nombre`, `versionStr`), all of them
optional. The engine does not expose objects: it passes a table of services
and, on each draw, a context with the ImGui context and the size of the area.
A mod that draws calls `ImGui::SetCurrentContext(ctxImgui)` before painting.

The services table is *append-only*: new fields go at the end. The only
difference from the script API tables is that **the version goes first**, so a
mod compiled against an earlier version always reads its version at the same
offset. The services it offers are:

| Service | What it does |
|---|---|
| `version` | Version of the mod API the engine offers (first, fixed offset). |
| `registrarPanel(id, titulo, dibujar, datos)` | Registers a GUI panel of the mod. Returns whether it was registered. |
| `contarObjetos()` | Objects in the open scene. |
| `obtenerObjeto(indice, salida)` | Data of an object (name, id, whether it has a collider, how many components it has). |
| `contarComponentes(indiceObjeto)` | Components an object of the scene has. |
| `obtenerComponente(indiceObjeto, indiceComponente, salida)` | Data of a component (its type). |
| `nombreProyecto()` | Name of the open project (empty string if there is none). |
| `contextoImGui()` | The engine's ImGui context, opaque: the mod passes it to `ImGui::SetCurrentContext()` to draw with it. |

### 18.6 Mod panels

A mod can open its own windows inside the editor. They are registered with
`registrarPanel()` from `init()` (or from `update()`, on the fly): each panel
receives an identifier (unique within the mod), a visible title and the
callback that draws its content.

The engine opens the panel's window, hands it the drawing context (the ImGui
context, the size of the available area and the frame delta) and saves its
open/closed state together with the rest of the editor's windows. That is why
mod windows also appear in the **Windows** menu of the main bar, with their
checkbox, and their state is saved with the project.

A mod that implements `dibujar()` does not need to register anything: the
engine opens a window of its own for it, titled with the mod's visible name,
and calls `dibujar()` inside it every frame.

When the mod is unloaded, its panels are removed: the editor never draws a
window whose binary has already been closed.

### 18.7 How to create a mod

A mod is a **separate project**: it is not built with the engine and does not
go into its repository or its installer. It is built separately, and the result
is a `.fmod` that is copied into the engine's mods folder.

**1. The project.** The mod uses only the engine's public API
(`src/Mods/ApiMod.h`, a header with POD tables) and **its own copy of ImGui**:
it cannot link against the engine (it is an executable, not a library), and the
ImGui context it uses is the engine's, which is handed to it as opaque. That is
why it has to compile **the same ImGui sources the engine uses**, so the context
structures match in memory; if the engine updates ImGui, the mod is recompiled.

**2. The code.** The binary exports a single symbol, with the mod interface in a
table of function pointers:

```cpp
extern "C" FUNSHI_MOD_EXPORT int funshi_mod_api(FunshiMods::IMod** salida);
```

It returns the API version it was compiled with (`0` if it cannot work with
that engine). The interface has `init`, `update`, `dibujar`, `shutdown`,
`nombre` and `versionStr`, all of them optional. From `init()` the mod
registers its panels with `registrarPanel()` and draws them with ImGui widgets,
after setting the context the engine hands it:

```cpp
ImGui::SetCurrentContext(static_cast<ImGuiContext*>(contexto->ctxImgui));
```

**3. The manifest.** The package carries a `ManifiestoMod.json` at its root
with the fields of § 18.4. The `puntoEntrada` field is the path of the binary
**inside the package** (for example `bin/MiPrimerMod.dll`), with `/` as the
separator.

**4. Packaging.** The `.fmod` is a ZIP (it can be inspected with any ZIP tool)
with this structure:

```
MiPrimerMod.fmod
├── ManifiestoMod.json
└── bin/
    └── MiPrimerMod.dll
```

**5. Installation.** Copy the `.fmod` into the engine's mods folder (next to
the executable) and restart the editor: mods are loaded at startup.

A `.fmod` is for one system: the package carries one binary per platform, so it
has to be built on the target platform.

### 18.8 Trust

Mods are loaded with **full trust**: there is no signature or sandbox, as in
other engines with mods. A mod is code that runs inside the editor, with the
same permissions. Only install packages from authors you trust; the engine
cannot tell a benign mod from a malicious one.

### 18.9 Enabled state

Each mod's enabled state is saved per scope: engine mods in the editor's
general configuration (`Configuracion.json`) and project mods in the project's
configuration (`ConfiguracionProyecto.json`). A mod that is not in the map is
considered enabled by default.

### 18.10 Updates and scope of this version

There is no hot reload: mods are loaded at startup and unloaded on exit.
Updating a mod means replacing its `.fmod` and restarting the editor. This
version covers **packaging, loading and panels**: it discovers, validates and
orders the packages, extracts each one's binary to the cache, opens it and
initializes it; the mod receives the services table, is updated once per frame
and can register GUI panels of its own.

---

---

## 19. Scene inspection API

The engine publishes a contract so an external tool can read and modify a scene
without opening the editor. The tool that consumes it today is the **CLI**
(`FunshiEngineCLI`), which is a **separate project**: the engine publishes the
API and the CLI uses it; there is no command-line executable in this
repository.

The contract lives in `FunshiEngineGL/src/Inspeccion/`:

| File | What it provides |
|---|---|
| `ApiEscena.h` | The `IApiEscena` contract, the views and `versionApiEscena` |
| `PropiedadesComponentes.h/.cpp` | The variables of each component type |
| `TextoValor.h/.cpp` | Conversions between text and value |
| `InspeccionEscena.h/.cpp` | The implementation on top of the scene and the editor |

### 19.1 Contract version

`versionApiEscena` versions the inspection contract. It is **independent** of
the scripts' version (`versionRuntimeScript`): bumping one does not recompile
the projects' scripts or invalidate their cache. A tool checks the number at
startup and warns if it does not match the one it expects.

### 19.2 Querying the scene

`listarObjetos(filtro)` returns the scene objects that match the filter.
Filters accumulate (they are combined with each other):

| Filter | What it selects |
|---|---|
| `componente` | Objects that have that component (the canonical name and the aliases are accepted, such as `Camera` for `CameraComponent`) |
| `etiqueta` | Objects with that exact tag |
| `nombre` | By exact name, or partial if `nombreParcial` is enabled (case-insensitive) |
| `id` | A specific object |
| `tipoObjeto` | By type: `SimpleObject`, `Modelos3D`, `GameObject`... |
| `limite` | Maximum number of objects returned (0 = no limit) |

For each object it returns its id, name, tag, type, parent id, local position,
global position (composed with its parents'), number of components and the
number of components it has.

`componentesDe(id)` returns the object's components with their variables and
the current value of each one. `objetoPorId(id)` returns the object, or nothing
if it does not exist.

### 19.3 Modifying the scene

Every mutation goes through the editor's command manager, so it is undone the
same way as in the editor. Operations that fail do not leave the scene
half-done: they return `false` and the reason.

| Operation | What it does |
|---|---|
| `crearObjeto(nombre, idPadre)` | Creates a simple object. If the name is already in use, it gets a numeric suffix (`Enemigo 2`) |
| `establecerEtiqueta(id, etiqueta)` | Sets the tag |
| `crearComponente(id, tipo)` | Adds a component. It respects the catalog's prerequisites (a `RigidBody` needs a `Collider`) and does not allow two components of the same type |
| `quitarComponente(id, tipo)` | Removes a component |
| `asignarVariable(id, tipoComponente, variable, valor)` | Writes a variable of a component |
| `guardarEscena(prefijo)` / `cargarEscena(prefijo)` | Saves and loads the scene |

The scene is saved with a path **prefix**, just like the engine when it saves a
project: the index goes to `<prefix>BBDDObjetos.txt` and each object's binaries
to the `<prefix>/` folder.

### 19.4 Variables and their format

A variable's value is text, and the engine interprets it according to the
variable's type:

| Type | How it is written | Example |
|---|---|---|
| `Entero` | An integer | `12` |
| `Flotante` | A number (`nan` and infinities are rejected) | `1.5` |
| `Booleano` | `true`/`false` (or `1`/`0`) | `true` |
| `Texto` | The text as is | `assets/sonido.ogg` |
| `Vec2`, `Vec3`, `Vec4` | The numbers separated by spaces or commas | `1 2 3` |
| `Enumeracion` | One of the accepted values | `Puntual` |

The variables available per component type (in parentheses, the allowed values or the range; an out-of-range value is rejected with the reason and the scene does not change):

| Component | Variables |
|---|---|
| `Transform` | `position`, `scale`, `rotationAngle`, `rotationAxis` |
| `RigidBody` | `mass`, `active`, `useGravity`, `gravityScale`, `friction`, `sensor`, `layer`, `ccd`, `canSleep`, `freezePositionX/Y/Z`, `freezeRotationX/Y/Z` |
| `Light` | `type` (`Direccional`, `Puntual`, `Spot`), `ambient`, `diffuse`, `specular`, `attenuationConstant`, `attenuationLinear`, `attenuationQuadratic`, `spotCutOff` |
| `CameraComponent` | `fov` (1 to 179), `projection` (`Perspectiva`, `Ortografica`), `orthoSize` (> 0), `nearPlane` (> 0), `farPlane` (> 0), `speed` (>= 0), `pintar` (live preview) |
| `Material` | `ambient`, `diffuse`, `specular`, `emission`, `shininess`, `diffuseMap`, `specularMap`, `normalMap`, `emissionMap` |
| `Materiales` | `selectedRegion` |
| `Color` | `color` |
| `Grid` | `visible`, `color`, `size`, `separation` |
| `SpriteRenderer` | `texturePath`, `tint`, `size`, `uvRect` |
| `AudioSource` | `clipPath`, `volume`, `loop`, `autoplay` |
| `Musica` | `volume`, `fadeDuration`, `autoplay`, `repeatList` |
| `InterfaceComponent` | `htmlPath`, `active`, `anchor`, `offset`, `autoSize`, `size`, `z` |
| `Canvas` | `orden`, `renderMode` (`Pantalla`, `Camara`, `Mundo`), `camera` (name of the object with the camera; empty: the game's active camera), `planeDistance` (> 0), `pixelsPerUnit` (> 0) |
| `EsfereCollider`, `CubeCollider` | `radius`, `visibleInScene` |
| `CapsuleCollider` | `radius`, `height`, `axis` (`X`/`Y`/`Z`), `visibleInScene` |
| `MallaCollider`, `TilemapCollider`, `TerrenoCollider` | `visibleInScene` |
| `Skybox` | `visible`, `facePositiveX/NegativeX/PositiveY/NegativeY/PositiveZ/NegativeZ` |
| `Animador2D` | `columns`, `rows`, `firstFrame`, `lastFrame`, `fps`, `loop`, `playing` |
| `Model` | `path` |
| `Script` | `sourcePath`, `componentName`, `deferredLoad` |
| `Tilemap` | `tilesetPath` |
| `Terreno` | `dataPath`, `size`, `detailDistance`, `resolution` (vertices per side, 2^n + 1), `layerCount`, `layers` (the list as JSON: `[{"name", "color": [r, g, b], "texture", "textureSize"}]`) and, for the first four layers, `layer0Color`…`layer3Color`, `layer0Texture`…`layer3Texture`, `layer0TextureSize`…`layer3TextureSize` |

Notes:

- The engine's rotation is a global angle plus an axis: that is why it is
  exposed as two variables (`rotationAngle` in degrees and `rotationAxis`)
  instead of one.
- Material colors are RGB: the engine forces the alpha channel to 1.
- Changing a `Script`'s `sourcePath` variable discards the loaded behavior, so
  the engine compiles it again.
- Values are **validated before** being applied: a text that does not fit the
  type (for example `abc` in a numeric variable) is rejected with its reason
  and the scene does not change.

---

---

## 20. Particles and effects

A **particle emitter** is a component: it is added to any object from the
inspector ("Add component" tab) and releases particles at the object's
position. On its own, each particle is a flat-colored quad that shoots off in
the emitter's direction and fades out when its life ends.

### 20.1 What can be edited

The emitter panel has:

| Field | What it does |
|---|---|
| Active | Turns emission off or on without removing the component |
| Particles per second | How many particles it releases per second |
| Minimum life / Maximum life | How long they live (in seconds) |
| Minimum speed / Maximum speed | How fast they come out (world units per second) |
| Minimum size / Maximum size | How big they are born (world units) |
| Color | The color they are born with |
| Direction | The axis of the emission cone |
| Spread | How wide the cone opens (0 = all in the direction, 1 = 90-degree cone) |
| Gravity | The constant acceleration applied to them |
| Drag | The fraction of speed they lose per second |
| Rotation / Rotation speed | The quad's spin |
| Path (effect profile) | The effect's JSON (optional): typed by hand or assigned by dragging the `.json` from the content browser; **Remove** clears it |
| Particle texture | Image that overrides the profile's texture when drawing (assigned by dragging it from the browser; optional) |

Particles are drawn after sprites, with additive blending, and do not write
depth: the drawing order decides the overlap.

### 20.2 The effect profile

A profile is a JSON file that describes a complete effect: the texture, the
life, the speed, the gravity and the **size and color curves** over the life.
With a profile, its values take precedence over the emitter's (except the
rate, which still belongs to the emitter).

The format:

```json
{
  "version": 1,
  "nombre": "Humo",
  "textura": "particulas/humo.png",
  "vida": [0.6, 1.2],
  "velocidad": [1.0, 2.0],
  "aceleracion": [0.0, -1.0, 0.0],
  "rozamiento": 0.2,
  "tamanos": [0.4, 1.0, 1.2],
  "colores": [[1, 1, 1, 0.6], [0.5, 0.5, 0.5, 0.0]]
}
```

- `vida` and `velocidad` are `[minimum, maximum]` pairs.
- `aceleracion` is a triple (x, y, z).
- `tamanos` are the size multipliers per curve point: the first one is birth
  and the last one is death; in between they are interpolated linearly. A size
  of 0.4 that rises to 1.2 makes the particle grow.
- `colores` are the RGBA colors per curve point, with the same convention. A
  color that goes to alpha 0 makes the particle fade out.

All fields are optional. If the JSON is malformed (an inverted range, a color
with fewer than four components), the emitter is left without a profile and
the panel shows the reason.

The profile path is saved **relative to the project's assets folder**, just
like material textures.

### 20.3 The Animations and particles window

The **Animations and particles** window (**Windows** menu) is the effects
workshop: it configures the profile without needing an object in front of you
and generates the file that is later dragged onto an emitter.

- **Particles tab**: edits the current profile (name, life, speed,
  acceleration, drag, texture and the size and color curves, one point per
  row). The **Generate profile** button writes it as
  `Particulas/<name>.json` inside the project's assets: it appears in the
  content browser and from there it is dragged onto the profile field of an
  `EmisorParticulas`. Generating requires a valid name and does not overwrite
  an existing effect.
- Dragging a profile `.json` onto the tab's load area brings it back into the
  editor to tweak and regenerate it.
- **Prefabs** are handled from the **Hierarchy**: they are instantiated by
  dragging their `.prefab` onto the panel and saved by right-clicking the
  object (**Create prefab**). The full workflow is in chapter 4, "Prefabs:
  reusing whole hierarchies".
- **Animations tab**: points to where a 2D animation is configured (the
  inspector of the `Animador2D` component); a dedicated animation workshop will
  come with an asset format for them.

### 20.4 How it runs

The simulation runs in the editor and in game: an effect is visible while it is
being edited. The number of live particles is capped (4000 by default), so an
effect with many emitters cannot sink the frame: when the limit is reached, the
oldest particle is discarded.

Particles are **kinematic**: they do not collide with physics. If an effect
needs to bounce, it would have to be checked against the world.

### 20.5 From the console

The emitter is just another component, so the inspection API (section 19)
changes it like any other: `scene.component.create` with the
`EmisorParticulas` type, and `scene.component.set` with its variables
(`rate`, `lifeMin`, `lifeMax`, `speedMin`, `speedMax`, `sizeMin`, `sizeMax`,
`color`, `direction`, `dispersion`, `gravity`, `drag`, `rotation`,
`rotationSpeed`, `profilePath` and `active`).

---

## 21. Native game interface (Canvas)

Section 9 describes the **web** interface (an `.html` page shown inside the
game). This one describes the **native** interface: panels, images, texts and
buttons drawn by the engine, with no browser involved and no HTML needed.

Both coexist: a scene can have a web interface and one or more Canvases.

### 21.1 Creating the interface

- Right-click in the hierarchy or in the scene view, **UI** menu: **Canvas**,
  **Panel**, **Image**, **Text** or **Button**.
- If the selected object is inside a Canvas, the new element is created as its
  child. Otherwise a new Canvas is created and the element goes inside it.
- The **Button** comes with a text child holding the label, stretched over the
  whole button.
- Each element is a hierarchy object: it is renamed, reordered, enabled or
  disabled and undone like any other object. A disabled object is hidden
  together with its children.
- The interface components (`RectTransformUI`, `ImagenUI`, `PanelUI`,
  `TextoUI` and `BotonUI`) can only be added to an object that has a `Canvas`
  or hangs from one.
- **In the scene view**: when a Canvas or one of its elements is selected, the
  view shows the Canvas screen in a frame the size of its reference resolution
  (with the phone simulator, the phone's screen). The 3D gizmo does not appear
  with those objects, and the inspector hides the Transform section, because
  the rectangle sets the position.
  - Clicking an element selects it and dragging it moves it. The element at
    the same level as the selection is picked; a double click goes into the
    child underneath (for example, a button's label). Clicking an empty area
    of the frame selects the Canvas.
  - The handles of the selected element resize it with the opposite edge
    fixed. The dot is the pivot: dragging it does not move the element. The
    diamonds mark the anchors. Every change is undone with Ctrl+Z.

### 21.2 Components

- **Canvas**: the root of an interface.
  - **Mode**: **Screen** (on top of the whole game), **Camera** (on a plane in
    front of a camera) or **World** (a sign inside the scene). The last two are
    explained in section 21.6.
  - **Sort order**: among several Canvases, the one with the highest order is
    drawn on top.
  - **Scaling**: **Constant pixels**, with a fixed **Scale factor**, or **Scale
    with screen**, with a **Reference resolution** and a **Width or height**
    value that goes from following the width (0) to following the height (1).
- **RectTransformUI**: the element's rectangle relative to its parent's.
  - **Anchor min** and **Anchor max**: fractions from 0 to 1 from the parent's
    top left. When they match, the element sticks to that point; when they
    differ, it stretches with the parent and the size is added to the span.
    The presets offer the nine positions and **Stretch**.
  - **Pivot**: the point of the element that is placed on the anchor.
  - **Position** and **Size**: in pixels of the reference resolution.
- **PanelUI**: a colored rectangle. **Blocks the pointer** decides whether it
  hides clicks from what lies below.
- **ImagenUI**: a texture tinted by a color. The path is saved relative to the
  assets folder.
- **TextoUI**: text, font size, color, alignment (left, center or right) and
  **Wrap lines**. The size scales with the Canvas.
- **BotonUI**: normal, hover and pressed colors, and **Interactable**. If the
  object has an `ImagenUI`, the button uses its texture and takes its color as
  a tint. A button that is not interactable looks dimmed and gets no clicks.

An object without `RectTransformUI` draws nothing, and its children are placed
relative to its parent's rectangle.

### 21.3 Order and mouse

Inside a Canvas, drawing follows the hierarchy order: the parent before its
children and, among siblings, the lowest one ends up on top. Placement is
recomputed on its own when the window size changes.

The button is the only interactive element. The topmost element under the
pointer takes the mouse: a button gets the click, and a panel or image that
blocks the pointer hides what lies below. While the pointer is over the
interface, **the game stops turning the camera with the mouse**.

The click is delivered **by query**, not by callback: a script asks in its
update whether the button was pressed this frame. The state is cleared at the
end of the frame, so a click does not repeat.

### 21.4 From scripts

The interface handle is the object that holds the `Canvas`, and each widget is
a child element looked up by its **name**, at any depth. In C++ you can declare
the field and drag the Canvas from its inspector (**Assign interface to a
script** button):

```cpp
// El campo apunta al objeto del Canvas arrastrado.
REFLECT_COMPONENTE(hud, "Canvas")
```

It can also be obtained by the object's name:

```cpp
// C++
void* hud = servicios->interfazNativaDeObjeto("HUD");
servicios->interfazNativaEstablecerTexto(hud, "vida", "80");
if (servicios->interfazNativaBotonPulsado(hud, "botonStart")) {
    servicios->interfazNativaEstablecerVisible(hud, false);
}
```

```java
// Java
long hud = Nativo.interfazNativaDeObjeto("HUD");
Nativo.interfazNativaEstablecerTexto(hud, "vida", "80");
if (Nativo.interfazNativaBotonPulsado(hud, "botonStart")) {
    Nativo.interfazNativaEstablecerVisible(hud, false);
}
```

`interfazNativaDeObjeto` accepts the name of the Canvas object or of any object
that hangs from it. `interfazNativaEstablecerVisible` enables or disables the
Canvas object, and `interfazNativaEstablecerTexto` changes the element's
`TextoUI` or, if it has none, the first text inside it (such as a button's
label).

The functions are in the services table of section 13.4 (C++) and in the
table of section 15.2 (Java). All of them tolerate a null handle (they do
nothing) and return `false` if no element has that name.

### 21.5 Differences from the web interface

- The native one needs no browser engine: the engine draws the elements with
  its own screen drawing.
- The typeface is the font shipped with the engine, scaled per element. There
  is no custom TTF yet.
- Placement is relative to the **window**, not to the 3D viewport: in the
  editor, with the panels visible, the Canvas is drawn over them.
- Elements are looked up by name; there is no JSON state tree as in the web
  interface.
- Scenes saved with the previous native interface component (`UIComponent`)
  load without it: the engine warns and the interface is rebuilt with a
  Canvas.

### 21.6 Canvas in space: Camera and World modes

The **Camera** and **World** modes draw the Canvas on a plane of the 3D scene
instead of on top of the window. Elements, scaling and scripts work the same as
in Screen mode.

- **Camera**: the Canvas fills a plane in front of a camera, at the chosen
  **Distance** (in world units), and covers exactly what that camera sees. Use
  it for a HUD that stays behind objects closer than the plane, or for an
  interface with perspective.
  - **Camera**: the object with the camera. **Game's active camera** follows
    whichever camera is active at each moment. If the name does not exist, the
    inspector warns and the active camera is used.
  - Only its camera sees it. The editor also shows it in its view, in front of
    that camera, so it can be built.
- **World**: the Canvas is a sign inside the scene, on the XY plane of its
  Transform and facing +Z. It is moved, rotated and scaled with the gizmo like
  any object, and its elements follow it.
  - **Pixels per unit**: how many reference-resolution pixels fit in one world
    unit. With 100, a 400 × 200 Canvas measures 4 × 2 units.
  - The Canvas size is its reference resolution and does not change with the
    window.
- **Depth and text**: closer objects hide the Canvas. Text is drawn with the
  Noto Sans font shipped with the engine and stays sharp up close and far away.
  When exporting, the game carries the font in the `Fuentes` folder.
- **Mouse**: the click is computed with a ray from the active camera, and a
  collider (`CubeCollider` or `EsfereCollider`) closer than the Canvas blocks
  it. Screen-mode Canvases get the mouse before all others. Then, if several
  Canvases are under the pointer, Camera-mode ones go first and the rest from
  nearest to farthest. An element that blocks the mouse stops it for the ones
  behind; an empty area lets it through.
- **Multiplayer**: the engine's networking does not replicate objects; each
  player loads the same scene and draws its own Canvases. Everyone sees a
  World-mode sign, each from their own camera, and a Camera-mode HUD belongs
  only to the local player. A change made by a script (a text, hiding the
  Canvas) stays on that machine: for others to see it, the script sends it
  with `redEnviar` and each player applies it on receipt. Clicks are always
  local. For a HUD, leave the camera on **Game's active camera**: if other
  players' avatars carry a camera with the same name, the name could pick one
  of them.
- **In the editor**: the Canvas is visible in the scene view. Clicking an
  element selects it and dragging moves it on the Canvas plane; Ctrl+Z undoes
  it. Clicking an empty area selects the Canvas. The view outlines the Canvas
  and the selected element.

---

## 22. Screen effects

A screen effect is a fragment shader from the project (`.frag` or `.glsl`)
applied over the already drawn image of the scene: vignette, tint, slow
motion, noise, blur, whatever the shader does. The engine ships no effects of
its own; it ships the chain that applies them, the component that places them
in the scene and the workspace to write them.

### 22.1 The EfectoPantalla component

It is added like any component (**Add component** → **EfectoPantalla**) and
an object can have several.

- **Shader**: the project fragment (drag it from the explorer).
- **Camera mode**: the effect is always visible on the chosen **Camera** (or
  on the active game camera).
- **Zone mode**: the effect is visible when the camera is inside a **Box** or
  a **Sphere** of the given **Size**, centered on the object and rotating and
  scaling with its Transform. **Blend distance**: units outside the zone over
  which the effect fades in gradually.
- **Intensity** (0 to 1), **Fade in** and **Fade out** in seconds.
- **Order**: effects are applied from lowest to highest. **Priority**: if two
  zones use the same shader, the one with the highest priority wins.
- **Preview in editor**: the effect is also visible in the scene view.
- **Parameters**: the Inspector reads the `uniform`s the shader declares and
  shows them for editing (float, vec2, vec3, vec4, color and texture). A
  `vec4` with the word `color` in its comment is edited as a color. If the
  shader changes, the list updates by itself.

Script effects are applied after component effects.

### 22.2 Writing an effect

The fragment includes `efecto_comun`, which provides the image and the helper
functions. `uIntensidad` goes from 0 to 1: the effect should blend with the
original image by that value, so that fades work.

```glsl
#version 330 core
#include "efecto_comun"

uniform vec4 uTinte;  // color del tinte
uniform float uVineta;

void main() {
    vec3 original = muestra(vUv);
    vec3 conEfecto = original * uTinte.rgb * vineta(vUv, uVineta);
    FragColor = vec4(mix(original, conEfecto, uIntensidad), 1.0);
}
```

- Inputs: `vUv` (coordinate from 0 to 1), `uEscena` (the image),
  `uResolucion` (pixels), `uTiempo` (game seconds), `uTiempoEfecto` (seconds
  since the effect became visible), `uIntensidad` and `uParametros` (vec4 set
  by scripts).
- Helpers: `muestra(uv)`, `luminancia(color)`, `azar(p)`, `ruido(p)`,
  `ruidoFractal(p)`, `desenfoque(uv, radio)`, `distanciaCentro(uv)`,
  `vineta(uv, fuerza)` and `cuadroCine()`.
- When the file is saved, the game in Play reloads it by itself. If it does
  not compile, the effect is skipped and the error goes to the console; the
  Efectos workspace shows it while you type.

### 22.3 The Efectos workspace

The **Efectos** tab (`Ctrl+4`) is the shader workshop:

- On the left, the project's `.frag` and `.glsl` files and **New effect**,
  which creates `Efectos/<name>.frag` from a template.
- In the center, the fragment with GLSL highlighting. **Save** or `Ctrl+S`.
  Compile errors appear below the code.
- On the right, the live preview: the effect applied to a test pattern or to
  a project **Test image**, with the intensity, `uParametros`, the time (it can
  be paused) and the shader parameters. It recompiles with what you type,
  without saving.
- **Add to the selected object** puts an `EfectoPantalla` with that shader
  and the tested values on the object selected in the scene (`Ctrl+Z` undoes
  it).

### 22.4 From scripts

A script turns effects on, off and adjusts them without a component. The
path is relative to the project folder. They are only visible in the game and
are removed when the simulation stops.

```cpp
// C++: fades in over 0.2 s and out over 0.5 s
fijarEfectoPantalla("Efectos/lento.frag", 1.0f, 0.2f);
fijarParametroEfectoPantalla("Efectos/lento.frag", 0, 0.8f);  // uParametros.x
fijarEfectoPantalla("Efectos/lento.frag", 0.0f, 0.5f);
```

```java
// Java
Nativo.fijarEfectoPantalla("Efectos/lento.frag", 1.0f, 0.2f);
float ahora = Nativo.efectoPantalla("Efectos/lento.frag");
Nativo.quitarEfectosPantalla();
```

The functions are in the services table of section 13.4 (C++) and in the one
of section 15.2 (Java). Kotlin and Rust have the same ones
(`fijarEfectoPantalla`, `fijar_efecto_pantalla`).

---
