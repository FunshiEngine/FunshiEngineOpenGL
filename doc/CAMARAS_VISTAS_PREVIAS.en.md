# Cameras and live previews (Phase 2)

[Español](CAMARAS_VISTAS_PREVIAS.md) · **English** · [Português](CAMARAS_VISTAS_PREVIAS.pt.md) · [Русский](CAMARAS_VISTAS_PREVIAS.ru.md) · [Deutsch](CAMARAS_VISTAS_PREVIAS.de.md) · [日本語](CAMARAS_VISTAS_PREVIAS.ja.md)

Documentation of Phase 2: the camera went from being a global object (`Camera`)
to being a **component** (`CameraComponent`) attached to a `GameObject`, with
**live previews**: every camera with the *Preview* checkbox enabled renders the
scene to a texture (FBO) and shows it in its own ImGui window ("Preview:
\<name\>").

It includes the editing workflow ("Cameras" window), the fix for the crashes
that were found and the diagnosis of the black preview window bug.

---

## 1. Summary of what was built

| Piece | What it solves |
|---|---|
| `CameraComponent` | Camera as a component attachable to any `GameObject`; the view is derived from the owner's global `Transform`. Its own FPS navigation, view/projection matrices, `pintar` flag for the live preview. |
| `RenderTarget` | Render-to-texture with an FBO (framebuffer + color texture + depth renderbuffer), without GLAD/glew: the functions are loaded by pointer with `glfwGetProcAddress`. |
| "Cameras" window | Create cameras from the active view, choose which one is used for navigation, turn its preview on/off and delete them. |
| Previews | A passive ImGui window per camera that shows live what that camera sees. |
| Crash fixes | Serialization corruption with `CameraComponent` and a stack-buffer-overflow in the frustum marker (≥2 cameras). |
| Render fix | Black preview window due to the state of the FBO's destination buffer (`glDrawBuffer`). |

---

## 2. `CameraComponent` — the camera as a component

File: `src/Objetos/Componentes/CameraComponent.h` (+ `.cpp`).

Same pattern as `Light`: it is attached to a `GameObject`, usually an empty
object with a `Transform`. The view's position/orientation is derived from the
owner's **global** `Transform`, so the gizmo and the inspector can edit the
camera like any other object.

Internal state:

- `m_pos[3]`, `m_dir[3]`, `m_left[3]`, `m_up[3]` — base of the view.
- `yawX` / `yawY` — mouse rotation accumulators (FPS navigation).
- `speed` (5.0), `fov` (45°), `nearPlane` (0.1), `farPlane` (1000).
  - Note: the main pass used to use `gluPerspective(far=500)`; now
    `farPlane = 1000` is always used.
- `pintar` (bool, default `false`) — live preview flag. It is serialized
  together with the rest of the component.

Relevant API:

- `setUp(GameObject*)` — binds the camera to its owner.
- `getViewMatrix(float*)` / `getProjectionMatrix(float*, float aspect)` —
  uncached views; the view is recomputed from the current `Transform` (gizmo,
  picking and render share the same source of truth).
- `forward/back/left/right/up/down/diagonales(float dt)` and
  `updateYaw(dx, dy)` — FPS navigation (same API as the old `Camera`).
- `getPintar()/setPintar(bool)` — preview control.

---

## 3. `RenderTarget` — render to texture (FBO)

New file: `src/Rendering/RenderTarget.h` (+ `.cpp`).

Goal: paint the scene from any camera to a texture, without depending on
GLAD/glew. FBOs are an extension that the system's `gl.h` does not declare on
every platform; they are loaded by pointer with the same mechanism GLFW uses:

```cpp
typedef void (GLAPIENTRY* FN_BindFramebuffer)(GLenum, GLuint);
// ... 10 punteros: Gen/Delete/Bind Framebuffer y Renderbuffer,
//     FramebufferTexture2D, FramebufferRenderbuffer, RenderbufferStorage,
//     CheckFramebufferStatus ...
template <typename T>
void cargar(const char* nombre, T& destino) {
    if (!destino) destino = reinterpret_cast<T>(glfwGetProcAddress(nombre));
}
bool funcionesCargadas() {
    cargar("glGenFramebuffers", pfnGenFramebuffers);
    cargar("glBindFramebuffer", pfnBindFramebuffer);
    // ...
    return /* todos no nulos */;
}
```

Life cycle / operations:

- `resize(w, h)` — creates the FBO + RGBA8 texture (`GL_LINEAR` filter,
  `GL_CLAMP_TO_EDGE`) + `GL_DEPTH_COMPONENT24` depth renderbuffer, attaches
  color to `GL_COLOR_ATTACHMENT0` and depth, and checks
  `glCheckFramebufferStatus`. No-op if the size does not change (that is how
  the texture is reused between frames).
- `bind()` — `glBindFramebuffer(GL_FRAMEBUFFER, fbo)` **and also forces the
  FBO's draw/read buffer** (see §6.3, it is the fix for the black window):

```cpp
void RenderTarget::bind() {
    if (!fbo || !pfnBindFramebuffer) return;
    pfnBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glDrawBuffer(GL_COLOR_ATTACHMENT0);
    glReadBuffer(GL_COLOR_ATTACHMENT0);
}
```

- `unbind()` — goes back to framebuffer 0 (the window).
- FBOs are **reused per object between frames**: they are not recreated unless
  the size changes. This avoids texture churn on the GPU.
- If `funcionesCargadas()` fails (GPU without FBO), it prints
  `[RenderTarget] FBO no disponible en este GPU.` and the previews are simply
  not drawn.

---

## 4. Preview pipeline in `GameScene`

### 4.1 `dibujarViewportsPrevios()` — pass to the FBO

It runs **before** the main pass, every frame:

1. Iterates over the `GameObject`s with a `CameraComponent` and
   `getPintar() == true`.
2. `camara->setUp(objeto)` (binds to the owner).
3. Takes or creates the reused `RenderTarget` for that object.
4. `resize(400, 250)` → `bind()` → `glViewport(0,0,400,250)` →
   `glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT)` (analogous to the clean
   buffer fix; avoids garbage on the first frame).
5. Computes that camera's view/projection with `aspect = 400/250`.
6. `dibujarEscena(view, projection, objeto)` — the extra parameter is the
   **"eye"**: the camera that is looking. That camera's frustum marker is not
   drawn (it does not draw itself).
7. `RenderTarget::unbind()`.

```cpp
camara->setUp(objeto);
// reutilizar el FBO del frame anterior del mismo objeto...
target->resize(kPreviewW, kPreviewH);
target->bind();
glViewport(0, 0, kPreviewW, kPreviewH);
glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

float view[16], projection[16];
camara->getViewMatrix(view);
camara->getProjectionMatrix(projection,
                            kPreviewW / (float)kPreviewH);
dibujarEscena(view, projection, objeto);
RenderTarget::unbind();
```

Constants: `kPreviewW = 400`, `kPreviewH = 250` (`GameScene.h`).

### 4.2 Refactoring drawing with an "eye"

`dibujarEscena(view, projection, camaraOjo)` → `dibujarGameObjectsConOjo(...)`
→ `dibujarObjectConOjo(...)`. Before, drawing was done directly from the
`Camera`. Today the render shares the active camera's matrices, and frustum
markers are only painted for the cameras that are **not** the eye.

Main pass (`gameScene()`):

```cpp
dibujarViewportsPrevios();
RenderTarget::unbind();          // volver al framebuffer de la ventana
glViewport(0, 0, fbW, fbH);
// view/projection de getActiveCamera()
dibujarEscena(view, projection, activeCameraObject);
```

### 4.3 `pintarViewportsGUI()` — showing the textures

Inside `GUI()` (only when the editor is active, see §7):

- For each preview it draws `ImGui::Begin("Preview: <inputName>")`.
- A 400×250 `ImGui::Image` with **vertically flipped UVs** `(0,1) → (1,0)`:
  the FBO texture has its origin at the bottom left.
- The cast of the texture id to `ImTextureID` uses `(intptr_t)` so it is not
  truncated on 64-bit pointers.
- Fixed initial size with `ImGui::SetNextWindowSize(..., ImGuiCond_Once)`
  (floating/collapsible windows, with ImGui's native docking extension).

---

## 5. "Cameras" window — editing workflow

Inside `GUI()`: `pintarVentanaCamaras()` (a single unique window
`ventanaCamarasAbierta`, open by default).

### 5.1 `agregarCamaraEnVistaActiva()` — creating a camera

1. Ensures an active camera (`getActiveCamera()`); takes its global
   `Transform`.
2. Creates an empty `GameObject` (`Modelos3D(nullptr)`) through
   `editorController->createGameObject`.
3. Copies the **translation and rotation** of the active camera's global
   `Transform` (the new camera is born looking at the same thing).
4. A unique name like `"Camara N"` (`N` comes from `contadorCamaras`, with a
   collision check) — needed because ImGui identifies windows by title and the
   previews use the object's name.
5. `pintar = true` (its preview appears by itself), `setActiveCamera(creada)`
   and `selectObject(creada)` so it can be placed with the gizmo.

### 5.2 Window elements

- **“Add camera”** button → creates the camera in the active view (see above).
- List of objects with a camera; each row has:
  - `Selectable "Use"` → `setActiveCamera(objeto)` (navigation and the main
    view switch to that camera). Tooltip: *"Use this camera (navigation +
    view)"*.
  - `Checkbox "Preview"` → `camara->setPintar(...)` (turns its preview window
    on/off).
  - `SmallButton "Delete"` → deletes the camera. If it was the
    `requestedActiveCamera` it is cleared (so `getActiveCamera` recomputes).
    After mutating the list there is a `break` (do not keep iterating over
    nodes that no longer exist).

### 5.3 Resolving the active camera

`getActiveCamera()` (without infinite recursion; the seeding case only happens
once):

1. If `requestedActiveCamera` is still alive in `sceneRegistry` and keeps its
   `CameraComponent` → that is the active one. If it no longer exists, it is
   reset to `nullptr`.
2. Otherwise, the **first** camera in the scene (linear scan).
3. If the scene has none → it seeds an empty `"CamaraPrincipal"` object with a
   `Transform` (position `(0, 8, 40)`, looking along `-Z` towards the origin
   where the grid lives; the historical position `(1, 1, -50)` had its back to
   it) + `CameraComponent`, and retries.

`setActiveCamera(object)` checks that the object exists in `sceneRegistry` and
has a `CameraComponent`; only then does it assign it to
`requestedActiveCamera`.

---

## 6. Bugs found and fixed during Phase 2

### 6.1 Corruption when saving/loading with cameras (serialization)

**Symptom:** the app closed when adding cameras and saving/reloading the scene.

**Cause:** the scene is autosaved on exit and autoloaded on startup
(`main.cpp`). `ComponentFactory` only recognized the `"Camera"` type, but the
RTTI name serialization leaves is `"CameraComponent"` (the result of
`demangle(typeid(...).name())`). Since it did not recognize the name,
`loadComponent` skipped the component and the binary stream was left
**out of sync** → corrupt data and a crash when loading scenes that contained
cameras.

**Fix** in `src/Objetos/Componentes/ComponentFactory.cpp`:

```cpp
if (typeName == "CameraComponent" || typeName == "Camera")
    return std::make_unique<CameraComponent>();
```

`"Camera"` is kept as a backward-compatible alias.

### 6.2 Stack-buffer-overflow in the frustum marker

**Symptom:** crash (stack-buffer-overflow) with ≥2 cameras in the scene.

**Cause:** `dibujarMarcadorCamara` draws each camera's frustum octahedron with
an `edges[12][2]` table whose indices go from 0 to 7, but the vertices were in
two separate arrays `vN[4][3]` / `vF[4][3]` of 4 elements each. Accessing
`vN[7]` is an out-of-stack read. It was reproduced with gdb + ASan (build with
sanitizers, see §8).

**Fix:** a single array of 8 vertices:

```cpp
float vFrustum[8][3];   // se llena con los 4 del near + 4 del far
// edges[12][2] indexa 0..7 sobre vFrustum
```

### 6.3 Black preview window / "it does nothing"

**Symptom (user report):** *"the preview window does nothing, the idea is that
the camera is in that window"*: the window appeared but empty/inert.

**Diagnosis (how it was found):** a pixel probe was temporarily instrumented
inside the preview pass (read the FBO with `glReadPixels` and count non-black
pixels). Revealing result:

| Scenario | Non-black pixels (out of 100 000) |
|---|---|
| `dibujarEscena` on the FBO, without an explicit `glDrawBuffer` | **0** (empty texture) |
| With a control `glClear` (blue) before drawing | 23 180 (the FBO **does** draw) |
| With `glDrawBuffer(GL_COLOR_ATTACHMENT0)` + `glClear` | **92 330** |

The FBO wrote correctly; the problem was the **state of the destination
buffer**: in legacy GL contexts the FBO's `DRAW_BUFFER` can be left at
`GL_BACK`, so all draws are discarded and the texture stays black — exactly the
window "that does nothing".

**Fix** (twofold):

1. `RenderTarget::bind()` forces the FBO's correct destination:
   ```cpp
   glDrawBuffer(GL_COLOR_ATTACHMENT0);
   glReadBuffer(GL_COLOR_ATTACHMENT0);
   ```
2. The preview pass does an explicit `glClear(COLOR | DEPTH)` after `bind()` +
   `glViewport` (first frame without garbage).

**Minor finding (not fixed now):** `mallaScene` emits `glEndList()` without a
previous `glNewList` → it produces a benign `glGetError() == 0x0502`
(GL_INVALID_OPERATION) tolerated by the fixed pipeline. There is also a
**benign** UBSan warning in `ImGuizmo.cpp:1029-1031` (value `4294967295` read as
`OPERATION`); it does not abort execution.

---

## 7. How the frame works (summary)

```
gameScene()                                   (cada frame)
  ├─ getActiveCamera()                          → cámara activa (+ "ojo")
  ├─ dibujarViewportsPrevios()                  → pasada FBO por cámara con "pintar"
  │    ├─ bind FBO reutilizado + viewport 400x250 + glClear
  │    ├─ getViewMatrix/getProjectionMatrix(400/250)
  │    └─ dibujarEscena(view, proj, ojo)        → escena + marcadores (menos el ojo)
  ├─ RenderTarget::unbind() + glViewport(0,0,fbW,fbH)
  ├─ dibujarEscena(view, proj, activeCameraObject)  ← pasada principal (ventana)
  ├─ picking + gizmo ImGuizmo (sobremirada)
  └─ si isEditorActivo():
       GUI()
         ├─ pintarViewportsGUI()                → ventanas "Vista previa: <nombre>"
         └─ pintarVentanaCamaras()              → ventana "Cámaras"
```

- The **previews** are rendered every frame (a cheap 400×250 pass); the
  **windows** are only drawn when the editor is active.
- The main pass always goes back to framebuffer 0 with the full viewport, so
  touching the FBOs does not dirty the main window.

---

## 8. Verification and reproduction

**Build (Debug with sanitizers, an important detail):** CMake enables
AddressSanitizer + UBSan by default — that is how the overflow in §6.2 was
caught.

```bash
cmake --build build --target FunshiEngineGL -j4
```

> Historical note: to reproduce these bugs, diagnostic instrumentation was used
> temporarily (a camera hot-wire at startup and a pixel probe controlled by
> environment variables). Both branches were reverted and the final code does
> not contain them; the fixes were verified with the Debug build's sanitizers.

---

## 9. Files created / modified

| File | Change |
|---|---|
| `src/Rendering/RenderTarget.h` / `.cpp` | **New.** Render-to-texture FBO with `glfwGetProcAddress` pointers. |
| `FunshiEngineGL/FunshiEngineGL.vcxproj` / `.filters` | **Removed.** It carried absolute paths from another machine (`glad.c` in a downloads folder) and CMake already generates the Visual Studio projects: the build's `.sln` is enough. |
| `src/Objetos/Componentes/CameraComponent.h` / `.cpp` | Camera as a component + `pintar` flag. |
| `src/GUI/ObjetosGUI/Camera/SettingsCamera.h` / `.cpp` (and registration in the GUI) | Inspects `CameraComponent`, exposes FOV / planes / speed and the preview checkbox. |
| `src/Objetos/Componentes/ComponentFactory.cpp` | Accepts `"CameraComponent"` (fix §6.1). |
| `src/Scenes/GameScene.h` / `.cpp` | `dibujarEscena`/`dibujar*ConOjo` with an eye; `dibujarViewportsPrevios`; `pintarViewportsGUI`; `pintarVentanaCamaras`; `getActiveCamera`/`setActiveCamera`/`agregarCamaraEnVistaActiva`; marker with `vFrustum[8][3]` (fix §6.2); preview pass with `glClear` (fix §6.3). `GUI()` restored in the header. |
| `src/Rendering/RenderTarget.cpp` | `glDrawBuffer`/`glReadBuffer` in `bind()` (fix §6.3). |

---

## 10. Usage (editor workflow)

1. Open the editor and press `E` (menu/editor active → the "Cameras" window
   and the previews appear).
2. Position the current view (WASD + FPS mouse).
3. In "Cameras" → **Add camera**: an empty object with a camera is created at
   that position/orientation, it stays selected (it is moved with the gizmo,
   `1`/`T` for translation, `2`/`R` for rotation, `3`/`U` for scale), its
   preview "Preview: Camara N" appears enabled and it becomes the active
   camera.
4. **Use** on another camera → navigation and the main view switch to it.
5. **Preview** (checkbox) → turns each preview window on/off.
6. **Delete** → deletes the camera (and its window).
7. On close, the scene is autosaved; on open it is autoloaded (without
   corruption).

---

## 11. Pending items / possible next steps

- [ ] Connect the preview window with **selection**: click inside a preview to
      choose that camera (today it is passive).
- [ ] Show the preview windows during gameplay as a "camera monitor": the FBO
      pass already runs every frame, but the windows are only drawn with the
      editor active.
- [ ] Clean up the orphan `glEndList()` in `mallaScene`.
- [ ] Versioning/validation of the binary serialization (it would avoid the
      kind of desynchronization in §6.1 for future component changes).

> Solved after this phase: the `ImGuizmo` UBSan warning (invalid operation
> 4294967295) was fixed by initializing `mOperation` at the start of
> `Manipulate`; physics no longer simulates outside Play mode; and the gizmo no
> longer produces visual doubles with the collider's wireframe.
