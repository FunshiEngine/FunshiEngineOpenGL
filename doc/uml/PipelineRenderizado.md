# Pipeline de Renderizado — FunshiEngineOpenGL

**Español** · [English](PipelineRenderizado.en.md) · [Português](PipelineRenderizado.pt.md) · [Русский](PipelineRenderizado.ru.md) · [Deutsch](PipelineRenderizado.de.md) · [日本語](PipelineRenderizado.ja.md)

Documentación técnica detallada paso a paso del subsistema gráfico (`Rendering/`, `Iluminacion/`), desde el backend OpenGL 3.3/4.3 Core y OpenGL ES 3.0 hasta cada pasada de cuadro, shaders, sombras, visibilidad, `LoteEstatico`, clústeres, Hi-Z, terreno CDLOD, 2D, partículas, Canvas 3D SDF y post-procesado.

---

## 1. Backend Gráfico (`Rendering/Backend/`)

Ubicación: `CacheEstadoGL.{h,cpp}`, `IRenderBackend.h`, `OpenGL3Backend.{h,cpp}`, `OpenGL3Backend{Arreglos,Estado,Lectura,Targets,Texturas}.cpp`, `GLFuncs.h`, `CapacidadesGrafico.h`.

Convenciones de relaciones: `<|--` herencia, `<|..` implementación de interfaz, `*--` composición (propiedad), `o--` agregación, `-->` asociación/uso, `..>` dependencia (uso sin propiedad).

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

- **Identificadores**: cada recurso GPU se expone a los renderers como `Handle` (`uint64_t`), clave de los mapas de `OpenGL3Backend`.
- **`GpuMesh`**: VAO + 8 VBO/EBO; el instanciado usa además `vboInstancias_`, compartido entre dibujos.
- **`GpuLineBatch`** y **`GpuParticulasBatch`**: VAO + un VBO intercalado sin EBO (12 y 9 floats por vértice); `CanvasRenderer3D` reutiliza el formato de `GpuParticulasBatch`.
- **`GpuTarget`**: FBO con color `RGBA8` y profundidad `GL_DEPTH_COMPONENT24` legible como textura. **`GpuDepthTarget`** (mapa 2D con PCF por hardware) y **`GpuDepthCuboTarget`** (cubemap de 6 caras con un FBO compartido) solo tienen profundidad.
- **`lecturas_`**: anillo de 3 `LecturaColor` (PBO + fence `GLsync`).
- **`vaoPantallaCompleta_`**: VAO sin atributos que liga `drawFullscreenTriangle()`.
- **`GLFuncs`**: carga dinámica de punteros con `glfwGetProcAddress` en escritorio, o enlace directo a GLES3/EGL con `FUNSHI_GLES3`/Android.

### Disposición exacta de atributos de vértice (VAO)

| Recurso | Atributos de vértice | Formato / Uso |
|---|---|---|
| `GpuMesh` (`createMesh`) | `0`: pos (`vec3`), `1`: normal (`vec3`), `2`: UV (`vec2`), `3`: tangente (`vec3`), `4`: bitangente (`vec3`), `5`: `boneIds` (`vec4` float), `6`: `boneWeights` (`vec4`), EBO `GL_UNSIGNED_INT` | Mallas 3D (`MeshGPU`), skinning hasta 100 huesos y LODs concatenados en el mismo EBO |
| Instanciado (`drawMeshInstanced`) | `7..10`: 4 columnas `vec4` de matriz `mat4` (`divisor = 1`) en `vboInstancias_` (`GL_STREAM_DRAW`) | Restaurado a `divisor = 0` y deshabilitado tras `glDrawElementsInstanced` |
| `GpuLineBatch` (`LineBuilder`) | `0`: inicio (`vec3`), `1`: fin (`vec3`), `2`: lado (`float`), `3`: largo (`float`), `4`: RGBA (`vec4`) | 12 floats/vértice, 6 vértices/segmento |
| `GpuParticulasBatch` (`ParticulasBuilder` / `CanvasRenderer3D`) | `0`: pos (`vec3`), `1`: UV (`vec2`), `2`: RGBA (`vec4`) | 9 floats/vértice, quads sin EBO |

### Gestión de estado, lectura asíncrona y GLES3
- **Blend separado (`aplicarBlend`)**: `Alpha` usa `glBlendFuncSeparate(SRC_ALPHA, ONE_MINUS_SRC_ALPHA, ONE, ONE_MINUS_SRC_ALPHA)` y `Additive` usa `(SRC_ALPHA, ONE, ZERO, ONE)` para preservar el canal alfa `1.0` en FBOs mostrados en ImGui.
- **Caché de estado GL (`CacheEstadoGL`)**: el backend anota el programa en uso, la mezcla y su función, la prueba y la máscara de profundidad, el desplazamiento de polígonos y la textura de cada (unidad, objetivo), y solo llama a GL cuando el valor cambia. Las creaciones y subidas de texturas que enlazan en la unidad activa pasan por la caché; borrar una textura o un programa vuelve desconocido su nombre. Se invalida en `init()`, en `applyBaseState()` y con `invalidarEstadoCacheado()` después del dibujo de ImGui en el editor, el juego exportado y Android. `drawMesh` vuelve a ligar el EBO en cada dibujo.
- **Texturas**: soporta `RGBA8`, `R8` y `R16` (en GLES3/Android `R16` se promueve a `GL_R32F`), `GL_TEXTURE_2D_ARRAY` y `GL_TEXTURE_CUBE_MAP`.
- **Lectura asíncrona (`OpenGL3BackendLectura.cpp`)**: anillo de 3 slots `GL_PIXEL_PACK_BUFFER` + `glFenceSync` consultados de forma no bloqueante (`glClientWaitSync(..., 0, 0)`) para alimentar `OclusionHiZ` sin bloquear la GPU.
- **Estado y copias de profundidad**: `clearScreenRgba(rgba)` limpia FBOs con canal alfa arbitrario (horneado de impostores), y `copyDepthTarget(origen, destino, cara)` copia buffers de profundidad vía `glBlitFramebuffer(..., GL_DEPTH_BUFFER_BIT, GL_NEAREST)` para reutilizar mapas de sombra estáticos sin unidades de textura extra.
- **Disponibilidad (`GLFuncs::available()`)**: devuelve `GLFuncs::inicializado`, que `GLFuncs::init()` fija a `true` solo cuando se resolvieron todos los punteros obligatorios (shaders, programas, uniforms, texturas, VAO y VBO); `instanciadoDisponible()` y `lecturaAsincronaDisponible()` exigen además sus funciones opcionales.
- **Telemetría**: cada llamada de dibujo actualiza `Rendering::Estadisticas::global().registrarDibujo(1, triangulos)` (y `registrarInstancias()` en instanciado).

---

## 2. Sistema de Shaders y Mapa de Unidades de Textura (`Rendering/Shaders/`)

Ubicación: `GestorShaders.{h,cpp}`, `PreprocesadorShaders.{h,cpp}`, `AdaptadorGlslEs3.h`, `ShaderProgram.{h,cpp}`, `Shader{Malla,Terreno,Impostor,Lineas,2D,UI3D,Cielo,Sombras,Resaltado,Oclusion,Efectos}.h`, `Rendering/Mallas/CacheShadersMaterial.{h,cpp}`.

```mermaid
flowchart LR
    SRC["GLSL embebido / .frag en disco"] --> PRE["PreprocesadorShaders::preprocesar()<br/>resuelve #include (profundidad máx. 16,<br/>detecta ciclos, emite #line)"]
    PRE --> ES3["AdaptadorGlslEs3::adaptar()<br/>(en FUNSHI_GLES3 / Android:<br/>#version 300 es + precision highp)"]
    ES3 --> COMP["IRenderBackend::createProgram()"]
    COMP --> SP["ShaderProgram<br/>caché de uniformLocation sin cadenas temporales +<br/>tablas de uniforms indexados +<br/>deduplicación de valores (hasta 1024 locations)"]
    SP --> GS["GestorShaders (caché por nombre)"]
```

### Catálogo completo de fragmentos y programas embebidos

- **3 fragmentos reutilizables (`#include`)**:
  1. `"iluminacion"`: Blinn-Phong (`MAX_LIGHTS = 16`), sombras (`MAX_SHADOWS = 4`, 2D PCF 3×3 + cubo PCF 13 muestras + sesgo normal-offset + desvanecimiento de borde) y niebla lineal.
  2. `"resaltado_mascara"`: comparación de distancia lineal en espacio vista (rojo = visible, verde = ocluido).
  3. `"efecto_comun"`: uniforms estándar de post-procesado y utilidades (`luminancia`, `azar`, `ruido`, `ruidoFractal`, `muestra`, `desenfoque`, `distanciaCentro`, `vineta`, `cuadroCine`).
- **21 programas integrados**:
  `malla`, `terreno`, `terreno_profundidad`, `impostor_hornear_albedo`, `impostor_hornear_normal`, `impostor`, `linea`, `sprite`, `particulas`, `ui3d`, `cielo`, `cubemap`, `profundidad`, `profundidad_cubo`, `resaltado_silueta`, `resaltado_silueta2d`, `resaltado_distancia`, `resaltado_borde`, `copia_pantalla`, `hiz_reducir`, `efecto_paso`.
- **Transparencia y shaders personalizados por material**: `"malla"` expone `uTime`, `uUseTextureAlpha` y `uAlphaCutoff` (`IMaterial::ModoTransparencia`: `Opaco`, `RecorteAlfa` con `discard`, `Transparente` con mezcla alfa y `DepthMask = OFF`). `CacheShadersMaterial` compila programas `.frag` y `.vert` opcionales por material soportando `#include "iluminacion"`, recarga en caliente cada `500 ms`, caché de errores y respaldo automático a `"malla"`.
- **Materiales por pasada**: la pasada de objetos resuelve una vez por objeto el material de cada región (`MeshRenderer::resolverMateriales`) y lo usa para el orden, el instanciado, el lote estático y el dibujo; `MeshRenderer` guarda por material las texturas en GPU de sus cuatro slots mientras no cambien `IMaterial::revision` (nueva en cada setter de `Material` y al leerlo de disco) ni la generación de texturas (purga o cambio de `TextureManager`).

### Mapa de unidades de textura por shader

| Unidad | Shader `"malla"` | Shader `"terreno"` | Shader post-procesado (`PasadaEfectos`) |
|---|---|---|---|
| `0` | `uDiffuseTex` | Mapa de alturas (`R16`) | `uEscena` (FBO de escena) |
| `1` | `uSpecularTex` | Splatmap (`sampler2DArray` `RGBA8`, 4 capas/slice) | Textura personalizada 1 |
| `2` | `uEmissionTex` | Mapa de huecos (`R8`, `Nearest`) | Textura personalizada 2 |
| `3` | `uNormalTex` | — | Textura personalizada 3 |
| `4..7` | `uShadowMap0..3` (2D `sampler2DShadow`) | `uShadowMap0..3` | Texturas personalizadas `4..7` |
| `8..11` | `uShadowCube0..3` (`samplerCube`) | `uShadowCube0..3` | Texturas personalizadas `8..11` |
| `12` | — | Arreglo de albedos de capas (`sampler2DArray`, max 2048 px) | Textura personalizada 12 |
| `13` | — | Tabla de datos de capas (`cantidad x 3`, `RGBA8`) | Textura personalizada 13 |
| `14` | — | Arreglo de normales de capas (`sampler2DArray`) | Textura personalizada 14 |
| `15` | — | — | Textura personalizada 15 |

---

## 3. Secuencia Exacta de Renderizado por Cuadro (`SceneRenderer`)

Ubicación: `src/Scenes/GameSceneFrame.cpp`, `src/Rendering/Escena/SceneRenderer*.cpp`.

```mermaid
flowchart TD
    F1["1. GameScene::gameScene()<br/>LightSystem::collectLights() + sincronizar listener 3D + FrameContext"]
    F2["2. SceneRenderer::render() — abre CronometroEstadisticas y abrirPasadaEscena()"]
    F3["3. PasadaSombras::ejecutar() (1 vez por cuadro)<br/>hasta 4 proyectores (dir + cercanía) · CacheSombras estático/dinámico (copyDepthTarget) · instanciado + LOD sombras + terreno"]
    F4["4. dibujarViewportsPrevios()<br/>FBO 400x250 por cada CameraComponent con pintar==true (solo con interfaz del editor)"]
    F5["5. recogerResaltado() + PasadaEfectos (revisarArchivos 500ms + resolverEfectosComponentes)"]
    F6["6. Enrutamiento de destino principal<br/>(FBO efectos / FBO panel / destinoVentana_ para profundidad / FBO ventana)"]

    subgraph PASADA ["7. dibujarEscena(esPasadaPrincipal=true)"]
        P1["7.1 LineRenderer setup + Horizonte (Difuminado)"]
        P2["7.2 dibujarCielo() (3D): Skybox cubemap (LessEqual) o cielo procedural (uModoCielo 0..5)"]
        P3["7.3 dibujarGrillaEditor(): 2D adaptativa o GrillaRenderer (3 batches: 1px, 2px, ejes 3px)"]
        P4["7.4 Configurar horizonte, niebla y prepararLucesFrame() en MeshRenderer"]
        P5["7.5 Activar wireframe si modoMalla"]
        P6["7.6 dibujarGameObjectsConOjo():<br/>Hi-Z start -> DescarteObjetos -> ImpostorRenderer (opcional) -> ordenarDibujos -> agruparInstancias<br/>-> CacheLotesEstaticos -> dibujar lotes estáticos -> dibujar opacos -> dibujar impostores<br/>-> Hi-Z capture (PBO async) -> dibujar transparentes (DepthMask=OFF) -> marcadores<br/>-> clearDepth + capa PrimerPlano -> clearDepth + capa Overlay3D"]
        P7["7.7 dibujarTerrenos() (3D): QuadtreeTerreno CDLOD + TerrenoRenderer"]
        P8["7.8 dibujarTilemaps() (orden Z ascendente)"]
        P9["7.9 dibujarSprites() (orden Z ascendente)"]
        P10["7.10 Desactivar wireframe"]
        P11["7.11 dibujarParticulas(): pasada 0 alfa (atrás->adelante) + pasada 1 aditiva"]
        P12["7.12 dibujarCanvas3D(): Canvas en modo Cámara y Mundo (GeometriaCanvas + SDF ui3d)"]
        P13["7.13 dibujarGuiaEje() (24 segmentos hasta horizonte, 3px)"]
    end

    F8["8. dibujarResaltado() (si la selección es visible)<br/>silueta -> distancia horizontal -> borde vertical + halo / punteado"]
    F9["9. pasadaEfectos_->aplicar() (si efectos activos)<br/>componentes -> scripts vía ping-pong intermedia_[0/1]"]
    F10["10. Cierre: canvasRenderer3D_.finFrame() + cerrarPasadaEscena()"]
    F11["11. Editor/HUD/Gizmo: GUI() + WebUI + UIRenderer + GizmoController + ImGui::Render + Swap"]

    F1 --> F2 --> F3 --> F4 --> F5 --> F6 --> P1
    P1 --> P2 --> P3 --> P4 --> P5 --> P6 --> P7 --> P8 --> P9 --> P10 --> P11 --> P12 --> P13
    P13 --> F8 --> F9 --> F10 --> F11
```

---

## 4. Iluminación, Sombras y Mapas UV2 (`Iluminacion/`, `Rendering/Sombras/`, `Rendering/LuzHorneada/`)

Ubicación: `Iluminacion/{LightSystem,SeleccionLuces,MatrizLuz}.{h,cpp}`, `Rendering/Sombras/{PasadaSombras,MapaSombras,CacheSombras,UniformsSombras}.{h,cpp}`, `Rendering/LuzHorneada/UvLightmap.{h,cpp}`.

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
    PS->>ML: seleccionarProyectores() (máx. 4, tope ConfigRendimiento::sombras)
    Note over ML: Direccional: matrizDireccionalEnvolvente (texel-snapped)<br/>Spot: matrizLuzSpot (perspectiva 2*cutoff+4 deg)<br/>Puntual: matricesCaraCubo (6 caras 90 deg)

    loop Por cada slot 0..N-1
        PS->>MS: preparar(slot, resolucion, esCubemap)
        PS->>CS: calcular FirmaSombra (splitmix64) y consultar vigente()
        alt Firma vigente y sin mallas con skinning
            PS->>PS: registrarMapaSombraReutilizado(1 o 6)
        else Redibujar mapa(s)
            loop 1 cara (2D) o 6 caras (Cubo)
                PS->>MS: bindDepthTarget / bindDepthTargetCuboFace
                PS->>MR: intentarRenderSombraInstanciada / intentarRenderSombra (con LOD)
                PS->>TR: dibujarProfundidad(terreno, matrizLuz)
            end
            PS->>CS: recordar(slot, firma)
        end
    end
    PS->>MR: setSombras(proyectores, cantidad)
```

- **Selección de luces por objeto (`SeleccionLuces::seleccionar`)**: cuando la escena supera `LightSystem::kMaxLights (16)`, `MeshRendererLuces.cpp` suma los términos ambientales globales en `ambienteTotal_` y elige sin tope de candidatas las 16 luces con mayor `intensidadA(dist - radio) >= 1/256` por malla o grupo instanciado (incluyendo siempre direccionales y probando cono-esfera en spots), re-mapeando `uShadowLightIndex[0..3]` al subconjunto local.
- **Prioridad y caché estático/dinámico de sombras (`PasadaSombras`)**: con más de 4 luces proyectoras prioriza las `Direccional` y luego las `Spot`/`Puntual` más cercanas al foco de cámara; separa geometría estática + terrenos en `mapasEstaticos_` (`cacheEstaticas_`), cuantiza en pasos de `8.0f` m la profundidad direccional y usa esferas envolventes invariantes a rotación para objetos dinámicos, copiando la profundidad estática vía `copyDepthTarget` y redibujando encima solo los objetos dinámicos.
- **Mapas UV2 (`UvLightmap`)**: genera empaquetado sin solapamiento en CPU mediante `xatlas`, calcula `firmaMalla` (FNV-1a 64 bits) y persiste en caché binaria `"FUV2"` v1.

---

## 5. Visibilidad, LOD, Clústeres, Instanciado, `LoteEstatico` y Oclusión Hi-Z

Ubicación: `Rendering/Escena/{DescarteObjetos,OrdenDibujo,LoteEstatico,OclusionHiZ,PiramideProfundidad}.{h,cpp}`, `Rendering/Mallas/{NivelesDetalle,Clusteres,MeshRenderer*}.{h,cpp}`.

```mermaid
flowchart TD
    OBJ["Objeto con Model (capaDibujo == 0)"]
    C1{"1. DescarteObjetos<br/>Frustum (6 planos) -> Distancia -> Tamaño mín. px"}
    C2{"2. OclusionHiZ::tapada(AABB)<br/>PiramideProfundidad (cuadro anterior,<br/>delta pos <= 1m y ang <= 10 deg)"}
    LOD["3. NivelesDetalle::elegirNivelDetalle()<br/>meshoptimizer: >=0.25 LOD0, >=0.12 LOD1, >=0.06 LOD2, resto LOD3"]
    SORT["4. ordenarDibujos()<br/>Opacos (tramo log2 dist -> material -> frente->atrás)<br/>Transparentes al final (atrás->adelante)"]
    INST{"5. agruparInstancias()<br/>(malla, firmaMateriales, espejada, LOD)<br/>¿grupo.size() >= 2?"}
    DRAW_I["renderMeshInstanciada()<br/>glDrawElementsInstanced (attribs 7..10)"]
    BATCH{"6. LoteEstatico (cfg.loteEstatico)<br/>opaco, LOD 0, <=8192 tris, sin skinning,<br/>sin animador/script/RigidBody dinámico,<br/>bucket (celda 24m XZ, firmaMaterial, prioridad, flags) >= 2"}
    DRAW_B["CacheLotesEstaticos::construir()<br/>hornearLoteEstatico (máx. 65535 vértices) + caché FNV-1a<br/>dibujar con uModel = Identidad"]
    CLUST{"7. Clústeres (cfg.clusteres)<br/>¿LOD 0 y tris >= clusteresMinTriangulos?"}
    DRAW_C["dibujarRecortado()<br/>culling por meshlet (frustum+margen, cono normal, Hi-Z)<br/>juntarRangosAcotados(<=32) + glMultiDrawElements"]
    DRAW_S["intentarRenderMesh()<br/>dibujo directo por sub-malla"]
    HIZ_CAP["8. Antes del primer transparente:<br/>OclusionHiZ::capturar() -> shader hiz_reducir (256px)<br/>-> empacar 24-bit RGB -> PBO lectura asíncrona"]

    OBJ --> C1
    C1 -->|"Descartado"| DROP["registrarDescarte(Frustum/Distancia/Tamano)"]
    C1 -->|"Visible"| C2
    C2 -->|"Tapado y no seleccionado"| DROP2["registrarDescarte(Oclusion)"]
    C2 -->|"Visible"| LOD --> SORT --> INST
    INST -->|"Sí"| DRAW_I
    INST -->|"No"| BATCH
    BATCH -->|"Elegible y >= 2"| DRAW_B
    BATCH -->|"No"| CLUST
    CLUST -->|"Sí"| DRAW_C
    CLUST -->|"No"| DRAW_S
    DRAW_B --> HIZ_CAP
    DRAW_I --> HIZ_CAP
    DRAW_C --> HIZ_CAP
    DRAW_S --> HIZ_CAP
```

### Detalles técnicos clave de cada optimización
- **`LoteEstatico` (`Rendering/Escena/LoteEstatico.{h,cpp}`)**:
  - Agrupa sub-mallas estáticas de mallas distintas con igual `(celdaX, celdaZ)` (celda de `24.0f` m), `firmaMaterial`, `prioridadRender`, `flagsAtributos` (UVs, tangentes, UVs2) y `particion` (tope `65535` vértices por lote).
  - Transforma vértices (`M * p`), normales (`transpose(inverse(M3)) * n`) y tangentes/bitangentes (`M3 * t/b`) a espacio mundo; si `det(M3) < 0` invierte el orden `(tri[1], tri[2])` para mantener el frente con `uModel = Identidad`.
  - Calcula `huellaPiezasLote` (FNV-1a 64 bits sobre IDs, `mesh->idInstancia`, rangos, firma y matriz). Mientras no cambia, reutiliza el `Mesh` y su `MeshGPU` sin reconstruir ni re-subir VBOs; descarta entradas tras `120` cuadros sin uso notificando `MeshRenderer::descartarMallaGpu()`.
  - Cada vista tiene su caché (`CacheLotesPorVista`): la pasada principal y la vista previa de cada cámara, porque cada una descarta con su cámara y ve otras piezas, así dos vistas de la misma celda y material no vuelven a hornear el lote en cada cuadro. La caché de una vista previa que no se dibujó en el cuadro se desaloja con sus `MeshGPU`.
- **`Clusteres` (`Rendering/Mallas/Clusteres.{h,cpp}`)**:
  - Construye meshlets con `meshoptimizer` (`64` vértices / `124` triángulos o modo fino `32`/`32`), evalúa visibilidad con banda de guarda (`margenFrustum = 0.15f`) + precarga cercana (`radioCercano = 2.5f`), cono de normales y Hi-Z; si los índices visibles alcanzan `>= 95%` de la región dibuja la región completa en un solo llamado.
- **`OclusionHiZ` (`OclusionHiZ.{h,cpp}` + `PiramideProfundidad.{h,cpp}`)**:
  - Reduce la textura de profundidad a `256 px` de ancho con `hiz_reducir` empacando profundidad 24 bits con redondeo conservador hacia arriba (`+1`), construye una pirámide mip de máximos en CPU y prueba cada AABB en el nivel mip que cubre como máximo `4×4` téxeles.
- **Impostores 3D opcionales (`Impostor.{h,cpp}` + `ImpostorRenderer.{h,cpp}` + `ShaderImpostor.h`)**:
  - Controlados globalmente desde `ConfigRendimiento::Calidad` (`impostores`, `fraccionImpostor`, `resolucionImpostor`, `vistasImpostor`) y por objeto en `Model::ModoImpostor` (`Automatico`, `Siempre`, `Nunca`).
  - Hornea en GPU vistas ortográficas con fondo transparente en dos FBO `RGBA8` (albedo con canal alfa + mapa de normales en espacio tangente), guarda hasta `64` atlas LRU por `(malla, firmaMaterial, resolucion, vistas)` y dibuja carteles cilíndricos de 2 triángulos instanciados que reciben iluminación y sombras dinámicas; ante cualquier fallo de FBO o ángulos cenitales cae automáticamente a la malla 3D original.
- **Mallas dinámicas (`Mesh::revisionGeometria > 0`)**:
  - `Model::habilitarMallaDinamica()` clona la malla compartida con un nuevo `idInstancia` y `revisionGeometria >= 1` sin alterar `AssetManager`; las mallas dinámicas se excluyen de `LoteEstatico`, instanciado, LOD, clústeres e impostores, y `MeshRenderer::obtenerGpu` re-sube su `MeshGPU` e invalida límites locales cada vez que aumenta `revisionGeometria`.

---

## 6. Terreno CDLOD, 2D, Partículas, Canvas 3D SDF, Resaltado, Post-Procesado y Telemetría

- **Terreno CDLOD (`Rendering/Terreno/`)**:
  - `QuadtreeTerreno` selecciona nodos visibles sobre la grilla `(2^n + 1)` con `kCeldasGrilla = 32` y geomorphing de Strugar (`kInicioMorph = 0.66f`), dibujando cuadrantes individuales mediante rangos de índices sobre una única malla `33×33`.
  - `TerrenoRenderer` aplica actualizaciones parciales (`subirRegion`, `subirPinturaRegion`) al editar con pinceles, usa texturizado triplanar con anti-tiling estocástico (`textureGrad`) y libera cachés tras `120` cuadros sin uso.
  - Con instanciado en el backend y sin luces por nodo, los nodos consecutivos con el mismo rango de índices (el nodo entero o el mismo cuadrante) van en una sola llamada instanciada, con `uNodo` y `uMorph` de cada copia en las columnas 0 y 1 de los atributos `7..10`; solo se juntan nodos consecutivos, así que el orden de rasterización es el de la selección. La pasada de profundidad hace lo mismo; sin instanciado se dibujan uno por uno.
- **2D (`SpriteRenderer`, `TilemapRenderer`)**: comparten el shader `"sprite"`, ordenados por `Z` mundial ascendente con alpha blend activo y `DepthMask = OFF`. `TilemapRenderer` hornea una sola malla GPU por `id` de tilemap y solo la reconstruye si cambia `revision`. Los sprites consecutivos con la misma textura, filtro, región y tinte (`agruparSpritesContiguos`) se dibujan en una sola llamada instanciada (atributos `7..10`, `uInstanciado = 1`) que conserva el orden de rasterización; sin instanciado, uno por uno.
- **Partículas (`ParticulasRenderer`)**: un `GpuParticulasBatch` por `const PerfilParticula*`; pasada 0 con mezcla alfa ordenada de atrás hacia adelante por Z en espacio vista, y pasada 1 con mezcla aditiva (`BlendMode::Additive`) sobre billboards alineados a cámara. Los grupos se arman con los índices de perfil y de ruta propia que cada partícula guarda en las tablas de `SistemaParticulas` y se dibujan ordenados por la dirección del perfil y la ruta.
- **Canvas 3D SDF (`CanvasRenderer3D`, `AtlasFuente`, `GeometriaCanvas`)**: `AtlasFuente` genera un atlas SDF monocanal (`1024 px` ancho, contorno `128`) con `stb_truetype` desde `NotoSans-Regular.ttf`; `GeometriaCanvas` fusiona tramos contiguos (`Color`, `Imagen`, `Texto`) en quads sobre `PlanoCanvas` dibujados con `"ui3d"` (`fwidth` smoothstep en `0.5`).
- **Resaltado de selección (`ResaltadoSeleccion` + `SceneRendererResaltado.cpp`)**: 3 pasadas en pantallas auxiliares (`resaltado_silueta`/`resaltado_silueta2d` → `resaltado_distancia` horizontal → `resaltado_borde` vertical con halo exterior visible y contorno diagonal punteado cuando el objeto está ocluido).
- **Post-procesado (`PasadaEfectos` + `EfectosPantalla` + `ResolucionEfectos` + `ReflexionUniforms`)**:
  - Resuelve componentes `EfectoPantalla` (por volumen `Zona` con `distanciaMezcla` o por `Camara`, deduplicando por prioridad/intensidad) y concatena los efectos dinámicos de scripts (`EfectosPantalla::global()`).
  - Revisa cambios de archivos `.frag`/`.glsl` cada `500 ms` y refleja automáticamente los `uniform` personalizados (`float`, `vec2`, `vec3`, `vec4`, `ColorRGBA`, `sampler2D`).
  - Ejecuta la cadena en ping-pong sobre `intermedia_[0/1]` hacia el destino final.
- **Vista previa de materiales (`PreviewMaterial`)**: hasta `16` render targets de `128×128` con `MeshRenderer` propio y esfera `Primitivas3D::esferaUV(24, 32, 1.0f)`.
- **Telemetría (`EstadisticasCuadro`)**: ventana móvil de `60` cuadros en `Rendering::Estadisticas::global()` separando pasadas de escena (`abrirPasadaEscena`) de vistas previas/talleres (`llamadasDibujoOtros`), incluyendo `lotesEstaticos`, `objetosEnLoteEstatico`, `impostoresDibujados`, `impostoresHorneados`, `instancias`, `clusteres`, `descartados[4]`, `mapasSombra`, `mapasSombraReutilizados`, `mapasSombraEstaticosReutilizados`, `msDibujo`, `msFisica` y `msCuadro`.
