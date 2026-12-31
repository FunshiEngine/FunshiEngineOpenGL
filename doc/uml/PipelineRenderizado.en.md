# Rendering Pipeline — FunshiEngineOpenGL

[Español](PipelineRenderizado.md) · **English** · [Português](PipelineRenderizado.pt.md) · [Русский](PipelineRenderizado.ru.md) · [Deutsch](PipelineRenderizado.de.md) · [日本語](PipelineRenderizado.ja.md)

Detailed step-by-step technical documentation of the graphics subsystem (`Rendering/`, `Iluminacion/`), from the OpenGL 3.3/4.3 Core and OpenGL ES 3.0 backend to each per-frame pass, shaders, shadows, visibility, `LoteEstatico`, clusters, Hi-Z, CDLOD terrain, 2D, particles, 3D SDF Canvas, and post-processing.

---

## 1. Graphics Backend (`Rendering/Backend/`)

Location: `CacheEstadoGL.{h,cpp}`, `IRenderBackend.h`, `OpenGL3Backend.{h,cpp}`, `OpenGL3Backend{Arreglos,Estado,Lectura,Targets,Texturas}.cpp`, `GLFuncs.h`, `CapacidadesGrafico.h`.

Relationship conventions: `<|--` inheritance, `<|..` interface implementation, `*--` composition (ownership), `o--` aggregation, `-->` association/use, `..>` dependency (use without ownership).

```mermaid
classDiagram
    class IRenderBackend {
        <<interface>>
        +init() bool
        +available() bool
        +capacidades() CapacidadesGrafico
    }
    class OpenGL3Backend {
        -meshes_: unordered_map~Handle, GpuMesh~
        -lineBatches_: unordered_map~Handle, GpuLineBatch~
        -particulasBatches_: unordered_map~Handle, GpuParticulasBatch~
        -targets_: unordered_map~Handle, GpuTarget~
        -depthTargets_: unordered_map~Handle, GpuDepthTarget~
        -depthCuboTargets_: unordered_map~Handle, GpuDepthCuboTarget~
        -lecturas_: LecturaColor[3]
        -vboInstancias_: unsigned int
        -vaoPantallaCompleta_: unsigned int
    }
    class GpuMesh {
        <<struct>>
        +vao: unsigned int
        +buffers: unsigned int[8]
    }
    class GpuLineBatch {
        <<struct>>
        +vao: unsigned int
        +vbo: unsigned int
    }
    class GpuParticulasBatch {
        <<struct>>
        +vao: unsigned int
        +vbo: unsigned int
    }
    class GpuTarget {
        <<struct>>
        +fbo: unsigned int
        +depthTex: unsigned int
        +colorTex: unsigned int
    }
    class GpuDepthTarget {
        <<struct>>
        +fbo: unsigned int
        +depthTex: unsigned int
        +size: int
    }
    class GpuDepthCuboTarget {
        <<struct>>
        +fbo: unsigned int
        +depthCuboTex: unsigned int
        +size: int
    }
    class LecturaColor {
        <<struct>>
        +pbo: unsigned int
        +fence: void*
        +ancho: int
        +alto: int
        +orden: uint64_t
    }
    class CapacidadesGrafico {
        <<struct>>
        +versionMayor: int
        +versionMenor: int
        +esGLES: bool
        +compute: bool
        +drawIndirect: bool
        +multiDraw: bool
        +lecturaAsincrona: bool
    }
    class GLFuncs {
        <<namespace>>
        +init() bool
        +available() bool
        +instanciadoDisponible() bool
        +lecturaAsincronaDisponible() bool
    }

    SceneRenderer --> IRenderBackend : backend_
    IRenderBackend <|.. OpenGL3Backend
    OpenGL3Backend *-- GpuMesh
    OpenGL3Backend *-- GpuLineBatch
    OpenGL3Backend *-- GpuParticulasBatch
    OpenGL3Backend *-- GpuTarget
    OpenGL3Backend *-- GpuDepthTarget
    OpenGL3Backend *-- GpuDepthCuboTarget
    OpenGL3Backend *-- LecturaColor
    OpenGL3Backend ..> GLFuncs
    OpenGL3Backend ..> CapacidadesGrafico
```

- **Identifiers**: each GPU resource is exposed to the renderers as a `Handle` (`uint64_t`), the key of the `OpenGL3Backend` maps.
- **`GpuMesh`**: VAO + 8 VBO/EBO; instancing additionally uses `vboInstancias_`, shared across draws.
- **`GpuLineBatch`** and **`GpuParticulasBatch`**: VAO + one interleaved VBO without EBO (12 and 9 floats per vertex); `CanvasRenderer3D` reuses the `GpuParticulasBatch` format.
- **`GpuTarget`**: FBO with `RGBA8` color and `GL_DEPTH_COMPONENT24` depth readable as a texture. **`GpuDepthTarget`** (2D map with hardware PCF) and **`GpuDepthCuboTarget`** (6-face cubemap with a shared FBO) have depth only.
- **`lecturas_`**: ring of 3 `LecturaColor` (PBO + `GLsync` fence).
- **`vaoPantallaCompleta_`**: attribute-less VAO bound by `drawFullscreenTriangle()`.
- **`GLFuncs`**: dynamic pointer loading with `glfwGetProcAddress` on desktop, or direct GLES3/EGL linking with `FUNSHI_GLES3`/Android.

### Exact vertex attribute layout (VAO)

| Resource | Vertex attributes | Format / Usage |
|---|---|---|
| `GpuMesh` (`createMesh`) | `0`: pos (`vec3`), `1`: normal (`vec3`), `2`: UV (`vec2`), `3`: tangent (`vec3`), `4`: bitangent (`vec3`), `5`: `boneIds` (`vec4` float), `6`: `boneWeights` (`vec4`), EBO `GL_UNSIGNED_INT` | 3D meshes (`MeshGPU`), skinning up to 100 bones, and concatenated LODs in the same EBO |
| Instancing (`drawMeshInstanced`) | `7..10`: 4 `vec4` columns of `mat4` (`divisor = 1`) in `vboInstancias_` (`GL_STREAM_DRAW`) | Restored to `divisor = 0` and disabled after `glDrawElementsInstanced` |
| `GpuLineBatch` (`LineBuilder`) | `0`: start (`vec3`), `1`: end (`vec3`), `2`: side (`float`), `3`: length (`float`), `4`: RGBA (`vec4`) | 12 floats/vertex, 6 vertices/segment |
| `GpuParticulasBatch` (`ParticulasBuilder` / `CanvasRenderer3D`) | `0`: pos (`vec3`), `1`: UV (`vec2`), `2`: RGBA (`vec4`) | 9 floats/vertex, quads without EBO |

### State management, asynchronous readback, and GLES3
- **Separate blending (`aplicarBlend`)**: `Alpha` uses `glBlendFuncSeparate(SRC_ALPHA, ONE_MINUS_SRC_ALPHA, ONE, ONE_MINUS_SRC_ALPHA)` and `Additive` uses `(SRC_ALPHA, ONE, ZERO, ONE)` to preserve alpha `1.0` in FBOs displayed in ImGui.
- **GL state cache (`CacheEstadoGL`)**: the backend records the program in use, blending and its function, depth test and mask, polygon offset and the texture of each (unit, target), and only calls GL when the value changes. Texture creations and uploads that bind on the active unit go through the cache; deleting a texture or a program makes its name unknown. It is invalidated in `init()`, in `applyBaseState()` and with `invalidarEstadoCacheado()` after ImGui drawing in the editor, the exported game and Android. `drawMesh` rebinds the EBO on every draw.
- **Textures**: supports `RGBA8`, `R8`, and `R16` (on GLES3/Android, `R16` is promoted to `GL_R32F`), `GL_TEXTURE_2D_ARRAY`, and `GL_TEXTURE_CUBE_MAP`.
- **Asynchronous readback (`OpenGL3BackendLectura.cpp`)**: ring of 3 `GL_PIXEL_PACK_BUFFER` slots + `glFenceSync` polled non-blockingly (`glClientWaitSync(..., 0, 0)`) to feed `OclusionHiZ` without stalling the GPU.
- **State and depth blits**: `clearScreenRgba(rgba)` clears FBOs with an arbitrary alpha channel (impostor baking), and `copyDepthTarget(origen, destino, cara)` copies depth buffers via `glBlitFramebuffer(..., GL_DEPTH_BUFFER_BIT, GL_NEAREST)` to reuse static shadow maps without consuming extra texture units.
- **Availability (`GLFuncs::available()`)**: returns `GLFuncs::inicializado`, which `GLFuncs::init()` sets to `true` only when all mandatory pointers were resolved (shaders, programs, uniforms, textures, VAO, and VBO); `instanciadoDisponible()` and `lecturaAsincronaDisponible()` additionally require their optional functions.
- **Telemetry**: every draw call updates `Rendering::Estadisticas::global().registrarDibujo(1, triangulos)` (and `registrarInstancias()` when instanced).

---

## 2. Shader System and Texture Unit Map (`Rendering/Shaders/`)

Location: `GestorShaders.{h,cpp}`, `PreprocesadorShaders.{h,cpp}`, `AdaptadorGlslEs3.h`, `ShaderProgram.{h,cpp}`, `Shader{Malla,Terreno,Impostor,Lineas,2D,UI3D,Cielo,Sombras,Resaltado,Oclusion,Efectos}.h`, `Rendering/Mallas/CacheShadersMaterial.{h,cpp}`.

```mermaid
flowchart LR
    SRC["Embedded GLSL / .frag on disk"] --> PRE["PreprocesadorShaders::preprocesar()<br/>resolves #include (max depth 16,<br/>detects cycles, emits #line)"]
    PRE --> ES3["AdaptadorGlslEs3::adaptar()<br/>(on FUNSHI_GLES3 / Android:<br/>#version 300 es + precision highp)"]
    ES3 --> COMP["IRenderBackend::createProgram()"]
    COMP --> SP["ShaderProgram<br/>uniformLocation cache without temporary strings +<br/>indexed uniform tables +<br/>value deduplication (up to 1024 locations)"]
    SP --> GS["GestorShaders (cache by name)"]
```

### Complete catalog of embedded fragments and programs

- **3 reusable fragments (`#include`)**:
  1. `"iluminacion"`: Blinn-Phong (`MAX_LIGHTS = 16`), shadows (`MAX_SHADOWS = 4`, 2D 3×3 PCF + 13-sample cubemap PCF + normal-offset bias + border fade), and linear fog.
  2. `"resaltado_mascara"`: view-space linear distance comparison (red = visible, green = occluded).
  3. `"efecto_comun"`: standard post-processing uniforms and utilities (`luminancia`, `azar`, `ruido`, `ruidoFractal`, `muestra`, `desenfoque`, `distanciaCentro`, `vineta`, `cuadroCine`).
- **21 built-in programs**:
  `malla`, `terreno`, `terreno_profundidad`, `impostor_hornear_albedo`, `impostor_hornear_normal`, `impostor`, `linea`, `sprite`, `particulas`, `ui3d`, `cielo`, `cubemap`, `profundidad`, `profundidad_cubo`, `resaltado_silueta`, `resaltado_silueta2d`, `resaltado_distancia`, `resaltado_borde`, `copia_pantalla`, `hiz_reducir`, `efecto_paso`.
- **Per-material transparency and custom shaders**: `"malla"` exposes `uTime`, `uUseTextureAlpha`, and `uAlphaCutoff` (`IMaterial::ModoTransparencia`: `Opaco`, `RecorteAlfa` with `discard`, `Transparente` with alpha blending and `DepthMask = OFF`). `CacheShadersMaterial` compiles per-material `.frag` and optional `.vert` programs supporting `#include "iluminacion"`, 500 ms hot-reload, error caching, and automatic fallback to `"malla"`.
- **Materials per pass**: the object pass resolves the material of each region once per object (`MeshRenderer::resolverMateriales`) and uses it for sorting, instancing, the static batch and drawing; `MeshRenderer` stores per material the GPU textures of its four slots while neither `IMaterial::revision` (new on each `Material` setter and when read from disk) nor the texture generation (purge or `TextureManager` change) changes.

### Texture unit map per shader

| Unit | `"malla"` shader | `"terreno"` shader | Post-processing shader (`PasadaEfectos`) |
|---|---|---|---|
| `0` | `uDiffuseTex` | Heightmap (`R16`) | `uEscena` (scene FBO) |
| `1` | `uSpecularTex` | Splatmap (`sampler2DArray` `RGBA8`, 4 layers/slice) | Custom texture 1 |
| `2` | `uEmissionTex` | Hole map (`R8`, `Nearest`) | Custom texture 2 |
| `3` | `uNormalTex` | — | Custom texture 3 |
| `4..7` | `uShadowMap0..3` (2D `sampler2DShadow`) | `uShadowMap0..3` | Custom textures `4..7` |
| `8..11` | `uShadowCube0..3` (`samplerCube`) | `uShadowCube0..3` | Custom textures `8..11` |
| `12` | — | Layer albedo array (`sampler2DArray`, max 2048 px) | Custom texture 12 |
| `13` | — | Layer data table (`cantidad x 3`, `RGBA8`) | Custom texture 13 |
| `14` | — | Layer normal array (`sampler2DArray`) | Custom texture 14 |
| `15` | — | — | Custom texture 15 |

---

## 3. Exact Per-Frame Rendering Sequence (`SceneRenderer`)

Location: `src/Scenes/GameSceneFrame.cpp`, `src/Rendering/Escena/SceneRenderer*.cpp`.

```mermaid
flowchart TD
    F1["1. GameScene::gameScene()<br/>LightSystem::collectLights() + sync 3D listener + FrameContext"]
    F2["2. SceneRenderer::render() — opens CronometroEstadisticas and abrirPasadaEscena()"]
    F3["3. PasadaSombras::ejecutar() (once per frame)<br/>up to 4 casters (dir + proximity) · static/dynamic CacheSombras (copyDepthTarget) · instancing + shadow LOD + terrain"]
    F4["4. dibujarViewportsPrevios()<br/>400x250 FBO for each CameraComponent with pintar==true (only with editor interface)"]
    F5["5. recogerResaltado() + PasadaEfectos (revisarArchivos 500ms + resolverEfectosComponentes)"]
    F6["6. Main target routing<br/>(effects FBO / panel FBO / destinoVentana_ for depth / window FBO)"]

    subgraph PASADA ["7. dibujarEscena(esPasadaPrincipal=true)"]
        P1["7.1 LineRenderer setup + Horizon (Difuminado)"]
        P2["7.2 dibujarCielo() (3D): Skybox cubemap (LessEqual) or procedural sky (uModoCielo 0..5)"]
        P3["7.3 dibujarGrillaEditor(): adaptive 2D or GrillaRenderer (3 batches: 1px, 2px, 3px axes)"]
        P4["7.4 Configure horizon, fog, and prepararLucesFrame() on MeshRenderer"]
        P5["7.5 Enable wireframe if modoMalla"]
        P6["7.6 dibujarGameObjectsConOjo():<br/>Hi-Z start -> DescarteObjetos -> ImpostorRenderer (optional) -> ordenarDibujos -> agruparInstancias<br/>-> CacheLotesEstaticos -> draw static batches -> draw opaques -> draw impostors<br/>-> Hi-Z capture (async PBO) -> draw transparents (DepthMask=OFF) -> markers<br/>-> clearDepth + PrimerPlano layer -> clearDepth + Overlay3D layer"]
        P7["7.7 dibujarTerrenos() (3D): QuadtreeTerreno CDLOD + TerrenoRenderer"]
        P8["7.8 dibujarTilemaps() (ascending Z order)"]
        P9["7.9 dibujarSprites() (ascending Z order)"]
        P10["7.10 Disable wireframe"]
        P11["7.11 dibujarParticulas(): pass 0 alpha (back->front) + pass 1 additive"]
        P12["7.12 dibujarCanvas3D(): Canvas in Camera and World mode (GeometriaCanvas + SDF ui3d)"]
        P13["7.13 dibujarGuiaEje() (24 segments to horizon, 3px)"]
    end

    F8["8. dibujarResaltado() (if the selection is visible)<br/>silhouette -> horizontal distance -> vertical edge + halo / dashed"]
    F9["9. pasadaEfectos_->aplicar() (if active effects)<br/>components -> scripts via ping-pong intermedia_[0/1]"]
    F10["10. Teardown: canvasRenderer3D_.finFrame() + cerrarPasadaEscena()"]
    F11["11. Editor/HUD/Gizmo: GUI() + WebUI + UIRenderer + GizmoController + ImGui::Render + Swap"]

    F1 --> F2 --> F3 --> F4 --> F5 --> F6 --> P1
    P1 --> P2 --> P3 --> P4 --> P5 --> P6 --> P7 --> P8 --> P9 --> P10 --> P11 --> P12 --> P13
    P13 --> F8 --> F9 --> F10 --> F11
```

---

## 4. Lighting, Shadows, and UV2 Maps (`Iluminacion/`, `Rendering/Sombras/`, `Rendering/LuzHorneada/`)

Location: `Iluminacion/{LightSystem,SeleccionLuces,MatrizLuz}.{h,cpp}`, `Rendering/Sombras/{PasadaSombras,MapaSombras,CacheSombras,UniformsSombras}.{h,cpp}`, `Rendering/LuzHorneada/UvLightmap.{h,cpp}`.

```mermaid
sequenceDiagram
    participant SR as "SceneRenderer"
    participant PS as "PasadaSombras"
    participant ML as "MatrizLuz"
    participant CS as "CacheSombras"
    participant MS as "MapaSombras"
    participant MR as "MeshRenderer"
    participant TR as "TerrenoRenderer"

    SR->>PS: ejecutar(luces, duenos, objetos, camara)
    PS->>ML: seleccionarProyectores() (max 4, capped by ConfigRendimiento::sombras)
    Note over ML: Directional: matrizDireccionalEnvolvente (texel-snapped)<br/>Spot: matrizLuzSpot (perspective 2*cutoff+4 deg)<br/>Point: matricesCaraCubo (6 faces 90 deg)

    loop For each slot 0..N-1
        PS->>MS: preparar(slot, resolucion, esCubemap)
        PS->>CS: compute FirmaSombra (splitmix64) and check vigente()
        alt Valid signature and no skinned meshes
            PS->>PS: registrarMapaSombraReutilizado(1 or 6)
        else Redraw shadow map(s)
            loop 1 face (2D) or 6 faces (Cubemap)
                PS->>MS: bindDepthTarget / bindDepthTargetCuboFace
                PS->>MR: intentarRenderSombraInstanciada / intentarRenderSombra (with LOD)
                PS->>TR: dibujarProfundidad(terreno, matrizLuz)
            end
            PS->>CS: recordar(slot, firma)
        end
    end
    PS->>MR: setSombras(proyectores, cantidad)
```

- **Per-object light selection (`SeleccionLuces::seleccionar`)**: when the scene exceeds `LightSystem::kMaxLights (16)`, `MeshRendererLuces.cpp` accumulates global ambient terms into `ambienteTotal_` and picks without candidate cap the 16 lights with highest `intensidadA(dist - radio) >= 1/256` per mesh or instanced group (always including directional lights and testing cone-sphere for spots), remapping `uShadowLightIndex[0..3]` to the local subset.
- **Shadow caster priority and static/dynamic split (`PasadaSombras`)**: when more than 4 shadow-casting lights exist, prioritizes `Direccional` lights first and then the closest `Spot`/`Puntual` lights to the camera focus; separates static geometry and terrains into `mapasEstaticos_` (`cacheEstaticas_`), quantizes directional depth in `8.0f` m steps, and uses rotation-invariant bounding spheres for dynamic objects, blitting cached static depth via `copyDepthTarget` and redrawing only dynamic meshes on top.
- **UV2 maps (`UvLightmap`)**: generates non-overlapping CPU packing via `xatlas`, computes `firmaMalla` (64-bit FNV-1a), and persists into `"FUV2"` v1 binary cache.

---

## 5. Visibility, LOD, Clusters, Instancing, `LoteEstatico`, and Hi-Z Occlusion

Location: `Rendering/Escena/{DescarteObjetos,OrdenDibujo,LoteEstatico,OclusionHiZ,PiramideProfundidad}.{h,cpp}`, `Rendering/Mallas/{NivelesDetalle,Clusteres,MeshRenderer*}.{h,cpp}`.

```mermaid
flowchart TD
    OBJ["Object with Model (capaDibujo == 0)"]
    C1{"1. DescarteObjetos<br/>Frustum (6 planes) -> Distance -> Min px size"}
    C2{"2. OclusionHiZ::tapada(AABB)<br/>PiramideProfundidad (previous frame,<br/>delta pos <= 1m and angle <= 10 deg)"}
    LOD["3. NivelesDetalle::elegirNivelDetalle()<br/>meshoptimizer: >=0.25 LOD0, >=0.12 LOD1, >=0.06 LOD2, rest LOD3"]
    SORT["4. ordenarDibujos()<br/>Opaques (log2 dist bucket -> material -> front->back)<br/>Transparents at end (back->front)"]
    INST{"5. agruparInstancias()<br/>(mesh, firmaMateriales, mirrored, LOD)<br/>grupo.size() >= 2?"}
    DRAW_I["renderMeshInstanciada()<br/>glDrawElementsInstanced (attribs 7..10)"]
    BATCH{"6. LoteEstatico (cfg.loteEstatico)<br/>opaque, LOD 0, <=8192 tris, no skinning,<br/>no animator/script/dynamic RigidBody,<br/>bucket (24m XZ cell, firmaMaterial, priority, flags) >= 2"}
    DRAW_B["CacheLotesEstaticos::construir()<br/>hornearLoteEstatico (max 65535 verts) + FNV-1a cache<br/>draw with uModel = Identity"]
    CLUST{"7. Clusters (cfg.clusteres)<br/>LOD 0 and tris >= clusteresMinTriangulos?"}
    DRAW_C["dibujarRecortado()<br/>per-meshlet culling (frustum+margin, normal cone, Hi-Z)<br/>juntarRangosAcotados(<=32) + glMultiDrawElements"]
    DRAW_S["intentarRenderMesh()<br/>direct per-submesh draw"]
    HIZ_CAP["8. Before the first transparent:<br/>OclusionHiZ::capturar() -> hiz_reducir shader (256px)<br/>-> pack 24-bit RGB -> async PBO readback"]

    OBJ --> C1
    C1 -->|"Culled"| DROP["registrarDescarte(Frustum/Distancia/Tamano)"]
    C1 -->|"Visible"| C2
    C2 -->|"Occluded and not selected"| DROP2["registrarDescarte(Oclusion)"]
    C2 -->|"Visible"| LOD --> SORT --> INST
    INST -->|"Yes"| DRAW_I
    INST -->|"No"| BATCH
    BATCH -->|"Eligible and >= 2"| DRAW_B
    BATCH -->|"No"| CLUST
    CLUST -->|"Yes"| DRAW_C
    CLUST -->|"No"| DRAW_S
    DRAW_B --> HIZ_CAP
    DRAW_I --> HIZ_CAP
    DRAW_C --> HIZ_CAP
    DRAW_S --> HIZ_CAP
```

### Key technical details of each optimization
- **`LoteEstatico` (`Rendering/Escena/LoteEstatico.{h,cpp}`)**:
  - Groups static submeshes from distinct meshes sharing `(celdaX, celdaZ)` (`24.0f` m cell), `firmaMaterial`, `prioridadRender`, `flagsAtributos` (UVs, tangents, UVs2), and `particion` (`65535` vertex cap per batch).
  - Transforms vertices (`M * p`), normals (`transpose(inverse(M3)) * n`), and tangents/bitangents (`M3 * t/b`) into world space; if `det(M3) < 0`, flips `(tri[1], tri[2])` winding to maintain front-facing orientation with `uModel = Identity`.
  - Computes `huellaPiezasLote` (64-bit FNV-1a over IDs, `mesh->idInstancia`, ranges, signature, and matrix). While unchanged, reuses the `Mesh` and its `MeshGPU` without rebuilding or re-uploading VBOs; evicts entries after `120` unused frames, notifying `MeshRenderer::descartarMallaGpu()`.
  - Each view has its own cache (`CacheLotesPorVista`): the main pass and the preview of each camera, because each one culls with its camera and sees other pieces, so two views of the same cell and material do not re-bake the batch every frame. The cache of a preview that was not drawn in the frame is evicted together with its `MeshGPU`.
- **`Clusteres` (`Rendering/Mallas/Clusteres.{h,cpp}`)**:
  - Builds meshlets with `meshoptimizer` (`64` vertices / `124` triangles, or fine mode `32`/`32`), evaluates visibility with guard band (`margenFrustum = 0.15f`) + near-range preload (`radioCercano = 2.5f`), normal cone, and Hi-Z; if visible indices reach `>= 95%` of the region, draws the entire region in a single call.
- **`OclusionHiZ` (`OclusionHiZ.{h,cpp}` + `PiramideProfundidad.{h,cpp}`)**:
  - Downsamples the depth texture to `256 px` width with `hiz_reducir`, packing 24-bit depth with conservative upward rounding (`+1`), builds a max mip pyramid on CPU, and tests each AABB at the mip level covering at most `4×4` texels.
- **Optional 3D Impostors (`Impostor.{h,cpp}` + `ImpostorRenderer.{h,cpp}` + `ShaderImpostor.h`)**:
  - Controlled globally via `ConfigRendimiento::Calidad` (`impostores`, `fraccionImpostor`, `resolucionImpostor`, `vistasImpostor`) and per object via `Model::ModoImpostor` (`Automatico`, `Siempre`, `Nunca`).
  - Bakes orthographic views on GPU with a transparent background into two `RGBA8` FBOs (alpha-masked albedo + tangent-space normal map), caches up to `64` LRU atlases keyed by `(mesh, firmaMaterial, resolucion, vistas)`, and draws instanced 2-triangle cylindrical billboards receiving dynamic lighting and shadows; falls back seamlessly to the original 3D mesh on FBO failure or steep zenith angles.
- **Dynamic meshes (`Mesh::revisionGeometria > 0`)**:
  - `Model::habilitarMallaDinamica()` clones the shared mesh with a new `idInstancia` and `revisionGeometria >= 1` without mutating `AssetManager`; dynamic meshes are excluded from `LoteEstatico`, instancing, LOD, clusters, and impostors, and `MeshRenderer::obtenerGpu` re-uploads `MeshGPU` and invalidates cached local bounds whenever `revisionGeometria` increases.

---

## 6. CDLOD Terrain, 2D, Particles, 3D SDF Canvas, Highlighting, Post-Processing, and Telemetry

- **CDLOD Terrain (`Rendering/Terreno/`)**:
  - `QuadtreeTerreno` selects visible nodes over the `(2^n + 1)` grid with `kCeldasGrilla = 32` and Strugar geomorphing (`kInicioMorph = 0.66f`), drawing individual quadrants via index ranges over a single `33×33` mesh.
  - `TerrenoRenderer` applies partial updates (`subirRegion`, `subirPinturaRegion`) during brush edits, uses triplanar texturing with stochastic anti-tiling (`textureGrad`), and frees caches after `120` unused frames.
  - With instancing in the backend and no per-node lights, consecutive nodes with the same index range (the whole node or the same quadrant) go in a single instanced call, with `uNodo` and `uMorph` of each copy in columns 0 and 1 of attributes `7..10`; only consecutive nodes are merged, so the rasterization order is that of the selection. The depth pass does the same; without instancing they are drawn one by one.
- **2D (`SpriteRenderer`, `TilemapRenderer`)**: share the `"sprite"` shader, sorted by ascending world `Z` with alpha blending enabled and `DepthMask = OFF`. `TilemapRenderer` bakes a single GPU mesh per tilemap `id` and only rebuilds it when `revision` changes. Consecutive sprites with the same texture, filter, region and tint (`agruparSpritesContiguos`) are drawn in a single instanced call (attributes `7..10`, `uInstanciado = 1`) that keeps the rasterization order; without instancing, one by one.
- **Particles (`ParticulasRenderer`)**: one `GpuParticulasBatch` per `const PerfilParticula*`; pass 0 with alpha blending sorted back-to-front by view-space Z, and pass 1 with additive blending (`BlendMode::Additive`) on camera-aligned billboards. The groups are built from the profile and own path indices that each particle stores in the `SistemaParticulas` tables and are drawn sorted by profile address and path.
- **3D SDF Canvas (`CanvasRenderer3D`, `AtlasFuente`, `GeometriaCanvas`)**: `AtlasFuente` generates a single-channel SDF atlas (`1024 px` width, contour `128`) with `stb_truetype` from `NotoSans-Regular.ttf`; `GeometriaCanvas` merges contiguous runs (`Color`, `Imagen`, `Texto`) into quads on `PlanoCanvas` drawn with `"ui3d"` (`fwidth` smoothstep at `0.5`).
- **Selection highlighting (`ResaltadoSeleccion` + `SceneRendererResaltado.cpp`)**: 3 passes on auxiliary targets (`resaltado_silueta`/`resaltado_silueta2d` → horizontal `resaltado_distancia` → vertical `resaltado_borde` with visible outer halo and diagonal dashed outline when the object is occluded).
- **Post-processing (`PasadaEfectos` + `EfectosPantalla` + `ResolucionEfectos` + `ReflexionUniforms`)**:
  - Resolves `EfectoPantalla` components (by `Zona` volume with `distanciaMezcla` or by `Camara`, deduplicating by priority/intensity) and appends dynamic script effects (`EfectosPantalla::global()`).
  - Polls `.frag`/`.glsl` file changes every `500 ms` and automatically reflects custom `uniform`s (`float`, `vec2`, `vec3`, `vec4`, `ColorRGBA`, `sampler2D`).
  - Executes the chain in ping-pong over `intermedia_[0/1]` into the final target.
- **Material preview (`PreviewMaterial`)**: up to `16` `128×128` render targets with a dedicated `MeshRenderer` and `Primitivas3D::esferaUV(24, 32, 1.0f)` sphere.
- **Telemetry (`EstadisticasCuadro`)**: `60`-frame sliding window in `Rendering::Estadisticas::global()` separating scene passes (`abrirPasadaEscena`) from previews/workshops (`llamadasDibujoOtros`), including `lotesEstaticos`, `objetosEnLoteEstatico`, `impostoresDibujados`, `impostoresHorneados`, `instancias`, `clusteres`, `descartados[4]`, `mapasSombra`, `mapasSombraReutilizados`, `mapasSombraEstaticosReutilizados`, `msDibujo`, `msFisica`, and `msCuadro`.
