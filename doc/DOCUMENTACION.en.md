# Editor technical documentation

[Español](DOCUMENTACION.md) · **English** · [Português](DOCUMENTACION.pt.md) · [Русский](DOCUMENTACION.ru.md) · [Deutsch](DOCUMENTACION.de.md) · [日本語](DOCUMENTACION.ja.md)

## 11. MotorGrafico/ folder structure

The engine keeps its data next to the executable (`{app}/MotorGrafico/`):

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

At startup, `EditorConfig::asegurarEstructuraProyecto()` creates the structure
and automatically migrates old projects (directly under `MotorGrafico/`) to
`MotorGrafico/Proyects/`, and the global config to `Configuraciones/`.

## 1. How to launch (without a terminal behind the window)

The executable does NOT need a terminal: at startup it redirects all console
output (stdout/stderr, cout/cerr, printf) to a log file, so no text is spat out
to any console.

- **Double-click** the binary (or open it with your file manager): no
  terminal.
- **`./ejecutar.sh`** (Linux only): builds if needed and launches the editor
  detached (in the background), writing to the log. It does not work on
  Windows (it is a bash script that expects the `build/FunshiEngineGL` binary
  without `.exe`); the equivalent there is launching `build\FunshiEngineGL.exe`
  as described below.
- **Linux desktop** (`.desktop` in `~/.local/share/applications/`):

  ```
  [Desktop Entry]
  Name=FunshiEngineGL
  Exec=/ruta/a/FunshiEngineGL/build/FunshiEngineGL
  Type=Application
  ```

Only a **manual launch from a terminal** (`./FunshiEngineGL`) keeps that
terminal as the process's parent; even then the output already goes to the log
and the terminal shows no garbage.

### 1.1 Launching on Windows

The Windows binary (`build\FunshiEngineGL.exe`, built as a GUI app, with no
console) is launched the same way as on Linux, but the **working folder
(`cwd`) matters**: relative assets —in particular the `Imagenes/` folder with
the browser's 36 icons— are looked up first next to the executable and then
relative to the `cwd`. If no path matches, the editor opens and works but the
icon grid stays empty, and the only clue is the `[IconosGUI]` lines in the log.
Therefore:

```bat
cd FunshiEngineGL
build\FunshiEngineGL.exe
```

Launching with a double-click from Explorer amounts to the same thing (the
`cwd` is the project folder). Do not launch the `.exe` from another folder
expecting it to "find" the assets by itself: in that case check the log to
confirm where it resolved `Imagenes/`.

## 2. Logs

- Folder: `logs/` **next to the executable** (created automatically).
- File: `FunshiEngineGL_AAAAMMDD_HHMMSS.log` (one per startup, with a UTC
  timestamp), in append mode if it already existed.
- It contains the GPU diagnostics, the render's `[diag]` messages and any
  error (`[MeshRenderer]`, `[IconosGUI]`, etc.).

On Windows the binary is built as a GUI app (`WIN32_EXECUTABLE`): it does not
open a console; the output also goes to the log.

## 3. Editor controls

| Key | Action |
|-------|--------|
| `E` | Toggles the editor interfaces ON/OFF. In free navigation (OFF) the cursor is locked to the center and hidden |
| `Right click` held over the scene | Navigate/look from the editor with the interfaces visible (cursor captured while held; releasing restores it) |
| `W` `A` `S` `D` | Forward / left / back / right (diagonals allowed and normalized) |
| `Space` / `Left Shift` | Up / down |
| `G` | Toggles the gizmo between **Local** (object axes) and **Global** (world axes, does not rotate with the object) |
| `1` or `T` | Gizmo: move (Translate) |
| `2` or `R` | Gizmo: rotate (Rotate) |
| `3` or `U` | Gizmo: scale (Scale) |
| `X` `Y` `Z` | Axis guide of the selected object (see section 4b) |
| `F5` / `F6` / `F7` | Simulate / pause-resume / stop the simulation |
| `Ctrl+S` | Save the project on the fly |
| `Ctrl+Z` / `Ctrl+Y` | Undo / redo |
| `Escape` | In play: it goes to the game and does not stop the simulation (stop it with `F7` or the simulation panel). While editing: return to the main menu |

The gizmo mode (Local/Global) can also be chosen in the **"Gizmo"** menu of the
editor's top bar, and it is persisted per project.

## 4. Configuration (persisted in JSON)

- **Mouse-look sensitivity (camera)**: 0.15 by default. It is adjusted in
  **Options** of the start menu (general configuration).
- **Movement sensitivity (WASD)**: 1.0 by default. It is adjusted only in
  **Options** of the start menu (general configuration).
- **Gizmo**: the operation (`gizmoOperacion`) and the coordinate system
  (`gizmoGlobal`) are saved per project (`editor` section of
  ConfiguracionProyecto.json).
- **Appearance** (`apariencia` in Configuracion.json, general): light/dark
  theme (dark by default), black-and-white mode, accent color (RGB) and the sky
  colors, which are two: `fondoSuperior` (zenith) and `fondoInferior` (ground),
  with `radioDifuminado` as the half-width of the transition around the
  horizon. The theme covers the whole ImGui palette (`TemaEditor`) and the
  background and effective grid color (`AparienciaUtil`).

## 4b. Grid, axes and axis guide (editor viewport)

- The **"Grilla"** object is created by the engine when the scene is opened
  (`GameScene::asegurarGrilla`) if it does not exist, with the `Grid`
  component. Only the first object with that component is drawn, and its panel
  exposes only **Visible** and **Color**: the grid is infinite and of fixed
  density (minor lines every `kSeparacionMenor` = 1 unit, a major one every
  `kMultiploMayor` = 5). The component's `tam`/`separacion` fields are still
  serialized so old scenes read the same, but they are not used for drawing.
- The radius of that circle is chosen by the user (Options -> Fade radius, 20
  to 600, 150 by default) and reaches the scene in
  `Apariencia::radioDifuminado`. `Difuminado` (a pure CPU module) is what turns
  it into the opaque stretch and the curve: the start is derived from the
  radius in a constant proportion (`kProporcionInicio` = 40/150) and the radius
  is clamped right there, so a corrupt value in the configuration does not
  leave the grid without a horizon. The grid and the axis guide receive the
  SAME `Difuminado` (with different subdivisions), which is why they always
  fade out in the same horizon circle.
- `GrillaRenderer` clips the grid to that circle centered on the camera: it is
  both the horizon and the drawing limit. The fade is radial and per vertex
  (alpha per vertex, with `LineBuilder` interpolating between endpoints): full
  opacity up to `dif.inicio` and a quadratic falloff to 0 at `dif.fin`. One
  line batch per width (minor 1 px, major 2 px, axes 3 px) = 3 draws per frame.
- The three axes (X red, Y green, Z blue) come from `GuiaEje::colorEje`: a
  single convention for the grid, the axis guide and the gizmo. The grid and
  the guide adjust that color for contrast against what lies beneath them
  (`AparienciaUtil::ejeContraste`): the grid's effective color for the grid,
  and that same color (or the background, if no grid is visible) for the guide,
  so that in black-and-white mode contrast is measured against the actual
  white or black. The adjustment scales brightness, so with a saturated axis
  it may not reach the minimum luminance difference of 0.35.

- **Gradient sky**: it is drawn as the first pass (before the grid and the
  objects) with a fullscreen triangle and a shader that interpolates between
  `fondoSuperior` (zenith) and `fondoInferior` (ground) according to the **view
  direction**, not the pixel position: the fragment shader unprojects the NDC
  onto the far plane, subtracts the camera and normalizes, so the sky moves
  with the camera (when looking up, the upper color takes more of the screen
  even if the pixel is in the lower part). The colors are resolved with
  `Cielo::coloresEfectivos`, which applies
  the B/W logic (both white/black depending on the theme) and normal mode
  (respects the chosen colors). The pass uses depth test ON + depth mask OFF so
  the sky stays "behind" all geometry without writing depth. The triangle is
  drawn by `IRenderBackend::drawFullscreenTriangle` (the backend owns the empty
  VAO the core profile requires for any draw).
- **Skybox (six-face cubemap)**: if there is a visible `Skybox` component with
  all 6 faces assigned, its cubemap replaces the gradient. The faces are
  decoded and uploaded only once per set of paths and modification dates
  (`CacheCubemap::claveDeCaras` decides invalidation) and a failed attempt is
  not repeated until a file changes; the warning is once per key, not per
  frame.
- The axis guide (`X`/`Y`/`Z` on the selected object) reuses the same fade
  constants (`SceneRenderer::dibujarGuiaEje` reads them from
  `GrillaRenderer`), with more subdivisions (24) because the line is much
  longer than a grid line.

## 5. State-machine movement (Input/EditorInput)

- The GLFW callbacks (keyboard/mouse) live in `src/Input/EditorInput.{h,cpp}`,
  outside `main.cpp`.
- `onKey` ONLY records the key state (PRESS/RELEASE). Every frame the loop
  calls `EditorInput::aplicarMovimiento(dt)`, which combines the active
  directions into a `[right, up, forward]` vector and normalizes it: diagonals
  (`W+A`, `W+D`, ...) move at the same speed as a single axis.
- Movement only applies in the **Editing** state and when ImGui is not
  capturing the keyboard (typing in a text field does not move the camera).
- The camera pitch is limited to +-89 degrees (`kPitchMaxGrados` in
  `CameraComponent.cpp`) so it does not "flip over".

## 6. "Scene" GameObject (scene root)

Each scene now has a root object called **"Scene"** (type `ObjetoEscena`,
derived from `SimpleObject` without geometry). This object is the structural
parent of **all the entities** in the scene: 3D objects, lights, cameras, etc.
It is created automatically when a scene is opened or created
(`SceneRegistry::createDefaultRoot`) and is serialized like any GameObject
(id 0, no mesh). The hierarchy visible in the browser/inspector reflects this
structure: objects created without a parent hang from "Scene". It is
compatible with older scenes: when loading an old root binary (saved with a
mesh), the leftover bytes remain unread (EOF) and do not break the format.

## 7. Audio system (AudioEngine + AudioSource)

- **AudioEngine** (`src/Audio/`): concurrent audio engine with a dedicated
  thread (`bucleAudio`). It receives commands through a mutex-protected queue
  (`reproducir`, `detener`, `detenerTodo`). It uses **MiniAudio** as the
  backend; if there is no audio device at startup, the engine stays muted (all
  calls return -1) without breaking anything.
- **AudioSource** (Component): attached to a GameObject. It stores the clip
  name (string, matching a file in the project's `Sonidos/`), volume (0-1),
  loop and autoplay. When entering **Play** mode
  (`GameScene::sincronizarAudioPlay`), the scene injects the `AudioEngine` into
  each `AudioSource` and fires the autoplay ones. When leaving play, it stops
  them all.
- **Inspector**: the `SettingsAudioSource` panel lets you edit the clip,
  volume, loop and autoplay and test playback/stop in the editor.
- **Persistence**: serialized length-prefixed (string + floats + bools)
  together with the GameObject; compatible with old scenes (new fields read
  0/false at the end).

## 8. Interface Creator (CreadorDeInterfaces)

Editor window (accessible from the **Windows > UI Creator** menu) for creating
UI assets in the current project's `Memory/Interfaces/<name>.json`. Features:

- **Interface list**: shows all of the project's interfaces; click to load one
  into the editing area.
- **Widget editing**: 5 types — Label, Button, Checkbox, Slider, TextInput.
  Each widget can have a **Sound** (dropdown with clips from `Sonidos/`).
- **Save**: writes the JSON to disk.
- **Activate on canvas**: the draft interface becomes the "active" one and is
  reflected in the `CanvasInterface` (dockable window for testing).
- **In-game use**: see section 9 (InterfaceComponent).

JSON format: name, title, width/height (px), array of widgets (type, label,
values, sound). The `CanvasInterface` paints the checkbox/slider/text state
live.

## 9. InterfaceComponent (player UI / HUD)

The `InterfaceComponent` component can be attached to ANY GameObject. It has
one field: **Interface name** (asset in `Memory/Interfaces/`). When entering
**Play mode** (`start == true`), `GameScene::GUI` looks for the first object
with an `InterfaceComponent` whose name is not empty, calls
`CreadorDeInterfaces::activarInterfaz(nombre)` (loads the JSON if it is not
active) and passes that `UserInterfaceCustom` to the `CanvasInterface`. Since
the canvas in play mode is a **fullscreen overlay** (`setModoPlay(true)`), the
interface is drawn **directly in front of the main camera** (the game's HUD).

The editable state (checkbox, slider, text) is kept between frames while the
same interface stays active (the creator's `interfazActiva_` instance
persists).

To add it: right click in the inspector > **Add Interface** > edit the asset
name.

## 10. Export game (standalone distribution)

From the editor: **File > Export game** menu (top bar). It opens a modal dialog
with the configuration:

| Field | Description |
|---|---|
| **Executable name** | Name of the final binary (without extension). |
| **Exported project name** | Name of the folder under `MotorGrafico/Exportaciones/`. |
| **Target platform** | Linux (native) or Windows (MinGW cross-compile). |

When you press **Export**, the engine runs on a separate thread (it does not
block the editor; indeterminate spinner in the dialog):

1. It generates a temporary CMake project with `BUILD_RUNTIME=ON`: the engine
   root builds **only its library** (no editor executable or tests) and
   `FUNSHI_JAVA=ON` includes support for Java scripts via JNI (the project's
   `.java` scripts travel along and run at run time).
2. It builds the library and the game executable. The binary uses a dedicated
   entry point (`main_juego.cpp`) that does **NOT include editor code**
   (GUIManager, MenuGUI, panels): only the game runtime (scene, physics,
   scripts, render, input). At startup it reads `JuegoExportado.json` next to
   itself and goes straight into game mode. ImGui is initialized for the
   runtime (basic context), without the editor's GUI infrastructure.
3. It packages into `MotorGrafico/Exportaciones/<name>/` with a **simplified**
   structure (without replicating the editor's hierarchy):
   - Executable (`<name>.exe` on Windows, `<name>` on Linux).
   - `Assets/` directly at the root (models, textures, etc. of the project).
   - `scenes/` with the project's scene (`Scene.db` and `SceneDir/`).
   - `scripts/` with the user sources (C++ and Java).
   - `cache/` with compiled script binaries (if any).
   - `include/` with the engine headers `BackendCpp` uses to compile the C++
     scripts on the first run.
   - `lib/` with the system `.so` files on Linux (Bullet, miniaudio, GLFW); on
     Windows the DLLs go next to the `.exe`, which is where the loader looks
     for them.
   - `JuegoExportado.json` with the project metadata.
   
   Editor files are **NOT included**: `Memory/Interfaces/`,
   `ConfiguracionProyecto.json`, `imgui.ini` or the `MotorGrafico/Proyects/`
   structure.

While the export is running, the dialog **cannot be closed** (neither with the
X nor with Close); when it finishes, it stays open showing the result until the
user closes it.

**C++ scripts of the exported game:** the sources travel with the project and
`BackendCpp` compiles them on the **first run** on the machine that runs the
game, with the class the scene declares. A C++ compiler is needed on that
machine (`g++`/`cl` in the PATH or the `FUNSHI_CXX` variable); the engine
headers are in `include/`. Later runs reuse the already compiled artifact.

**Requirements for the Windows cross-compile:** the MinGW toolchain
(`x86_64-w64-mingw32-g++`, `x86_64-w64-mingw32-gcc`, `windres`) and the
engine's dependencies (GLFW, Bullet, Assimp, ncurses) built for MinGW and
reachable by `find_package`. The exporter writes the toolchain
(`toolchain-mingw.cmake`) and passes it to configure with
`-DCMAKE_TOOLCHAIN_FILE`.

**Launching the exported game:**
```bash
# Linux
./MotorGrafico/Exportaciones/MiJuego/MiJuego

# Windows
MotorGrafico\Exportaciones\MiJuego\MiJuego.exe
```

The exported binary starts directly in game mode (double-click, no
arguments). In an engine binary the usual flags also work:
`--proyecto <name>` opens the project in editor mode and `--juego` forces game
mode without a manifest.
