# Rendering-Pipeline — FunshiEngineOpenGL

[Español](PipelineRenderizado.md) · [English](PipelineRenderizado.en.md) · [Português](PipelineRenderizado.pt.md) · [Русский](PipelineRenderizado.ru.md) · **Deutsch** · [日本語](PipelineRenderizado.ja.md)

Detaillierte technische Schritt-für-Schritt-Dokumentation des Grafik-Subsystems (`Rendering/`, `Iluminacion/`), vom OpenGL-3.3/4.3-Core- und OpenGL-ES-3.0-Backend über jeden Render-Pass pro Frame, Shader, Schatten, Sichtbarkeit, `LoteEstatico`, Cluster, Hi-Z, CDLOD-Terrain, 2D, Partikel, 3D-SDF-Canvas bis hin zum Post-Processing.

---

## 1. Grafik-Backend (`Rendering/Backend/`)

Speicherort: `CacheEstadoGL.{h,cpp}`, `IRenderBackend.h`, `OpenGL3Backend.{h,cpp}`, `OpenGL3Backend{Arreglos,Estado,Lectura,Targets,Texturas}.cpp`, `GLFuncs.h`, `CapacidadesGrafico.h`.

Beziehungskonventionen: `<|--` Vererbung, `<|..` Schnittstellenimplementierung, `*--` Komposition (Eigentümerschaft), `o--` Aggregation, `-->` Assoziation/Nutzung, `..>` Abhängigkeit (Nutzung ohne Eigentümerschaft).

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

- **Bezeichner**: Jede GPU-Ressource wird den Renderern als `Handle` (`uint64_t`) bereitgestellt, dem Schlüssel der Maps von `OpenGL3Backend`.
- **`GpuMesh`**: VAO + 8 VBO/EBO; das Instancing verwendet zusätzlich `vboInstancias_`, das zwischen Draw-Calls geteilt wird.
- **`GpuLineBatch`** und **`GpuParticulasBatch`**: VAO + ein verschachteltes VBO ohne EBO (12 bzw. 9 Floats pro Vertex); `CanvasRenderer3D` verwendet das Format von `GpuParticulasBatch` wieder.
- **`GpuTarget`**: FBO mit `RGBA8`-Farbe und als Textur lesbarer `GL_DEPTH_COMPONENT24`-Tiefe. **`GpuDepthTarget`** (2D-Map mit Hardware-PCF) und **`GpuDepthCuboTarget`** (Cubemap mit 6 Seiten und einem geteilten FBO) besitzen nur Tiefe.
- **`lecturas_`**: Ring aus 3 `LecturaColor` (PBO + `GLsync`-Fence).
- **`vaoPantallaCompleta_`**: VAO ohne Attribute, das `drawFullscreenTriangle()` bindet.
- **`GLFuncs`**: Dynamisches Laden der Zeiger mit `glfwGetProcAddress` auf dem Desktop oder direkte Bindung an GLES3/EGL bei `FUNSHI_GLES3`/Android.

### Genaues Layout der Vertex-Attribute (VAO)

| Ressource | Vertex-Attribute | Format / Verwendung |
|---|---|---|
| `GpuMesh` (`createMesh`) | `0`: pos (`vec3`), `1`: normal (`vec3`), `2`: UV (`vec2`), `3`: Tangente (`vec3`), `4`: Bitangente (`vec3`), `5`: `boneIds` (`vec4` float), `6`: `boneWeights` (`vec4`), EBO `GL_UNSIGNED_INT` | 3D-Meshes (`MeshGPU`), Skinning bis zu 100 Knochen und im selben EBO aneinandergehängte LODs |
| Instancing (`drawMeshInstanced`) | `7..10`: 4 `vec4`-Spalten einer `mat4`-Matrix (`divisor = 1`) in `vboInstancias_` (`GL_STREAM_DRAW`) | Nach `glDrawElementsInstanced` wieder auf `divisor = 0` zurückgesetzt und deaktiviert |
| `GpuLineBatch` (`LineBuilder`) | `0`: Start (`vec3`), `1`: Ende (`vec3`), `2`: Seite (`float`), `3`: Länge (`float`), `4`: RGBA (`vec4`) | 12 Floats/Vertex, 6 Vertices/Segment |
| `GpuParticulasBatch` (`ParticulasBuilder` / `CanvasRenderer3D`) | `0`: pos (`vec3`), `1`: UV (`vec2`), `2`: RGBA (`vec4`) | 9 Floats/Vertex, Quads ohne EBO |

### Zustandsverwaltung, asynchrones Auslesen und GLES3
- **Getrenntes Blending (`aplicarBlend`)**: `Alpha` verwendet `glBlendFuncSeparate(SRC_ALPHA, ONE_MINUS_SRC_ALPHA, ONE, ONE_MINUS_SRC_ALPHA)` und `Additive` verwendet `(SRC_ALPHA, ONE, ZERO, ONE)`, um den Alphakanal `1.0` in FBOs zu erhalten, die in ImGui angezeigt werden.
- **GL-Zustandscache (`CacheEstadoGL`)**: Das Backend merkt sich das verwendete Programm, Blending und seine Funktion, Tiefentest und -maske, Polygon-Offset und die Textur jedes (Einheit, Ziel) und ruft GL nur auf, wenn sich der Wert ändert. Texturerzeugungen und -uploads, die an die aktive Einheit binden, laufen über den Cache; das Löschen einer Textur oder eines Programms macht ihren Namen unbekannt. Er wird in `init()`, in `applyBaseState()` und mit `invalidarEstadoCacheado()` nach dem Zeichnen von ImGui im Editor, im exportierten Spiel und unter Android invalidiert. `drawMesh` bindet den EBO bei jedem Zeichenaufruf neu.
- **Texturen**: unterstützt `RGBA8`, `R8` und `R16` (unter GLES3/Android wird `R16` auf `GL_R32F` hochgestuft), `GL_TEXTURE_2D_ARRAY` und `GL_TEXTURE_CUBE_MAP`.
- **Asynchrones Auslesen (`OpenGL3BackendLectura.cpp`)**: Ring aus 3 `GL_PIXEL_PACK_BUFFER`-Slots + `glFenceSync`, nicht-blockierend abgefragt (`glClientWaitSync(..., 0, 0)`), um `OclusionHiZ` ohne GPU-Stall zu speisen.
- **Zustand und Tiefenkopien**: `clearScreenRgba(rgba)` löscht FBOs mit beliebigem Alphakanal (Impostor-Baking), und `copyDepthTarget(origen, destino, cara)` kopiert Tiefenpuffer per `glBlitFramebuffer(..., GL_DEPTH_BUFFER_BIT, GL_NEAREST)`, um statische Shadow-Maps ohne zusätzliche Textur-Einheiten wiederzuverwenden.
- **Verfügbarkeit (`GLFuncs::available()`)**: Gibt `GLFuncs::inicializado` zurück, das `GLFuncs::init()` nur dann auf `true` setzt, wenn alle Pflichtzeiger aufgelöst wurden (Shader, Programme, Uniforms, Texturen, VAO und VBO); `instanciadoDisponible()` und `lecturaAsincronaDisponible()` verlangen zusätzlich ihre optionalen Funktionen.
- **Telemetrie**: jeder Draw-Call aktualisiert `Rendering::Estadisticas::global().registrarDibujo(1, triangulos)` (und `registrarInstancias()` beim Instancing).

---

## 2. Shader-System und Textur-Einheiten-Zuordnung (`Rendering/Shaders/`)

Speicherort: `GestorShaders.{h,cpp}`, `PreprocesadorShaders.{h,cpp}`, `AdaptadorGlslEs3.h`, `ShaderProgram.{h,cpp}`, `Shader{Malla,Terreno,Impostor,Lineas,2D,UI3D,Cielo,Sombras,Resaltado,Oclusion,Efectos}.h`, `Rendering/Mallas/CacheShadersMaterial.{h,cpp}`.

```mermaid
flowchart LR
    SRC["Eingebettetes GLSL / .frag auf Datenträger"] --> PRE["PreprocesadorShaders::preprocesar()<br/>löst #include auf (max. Tiefe 16,<br/>erkennt Zyklen, gibt #line aus)"]
    PRE --> ES3["AdaptadorGlslEs3::adaptar()<br/>(unter FUNSHI_GLES3 / Android:<br/>#version 300 es + precision highp)"]
    ES3 --> COMP["IRenderBackend::createProgram()"]
    COMP --> SP["ShaderProgram<br/>uniformLocation-Cache ohne temporäre Strings +<br/>Tabellen indizierter Uniforms +<br/>Wert-Deduplizierung (bis zu 1024 Locations)"]
    SP --> GS["GestorShaders (Cache nach Name)"]
```

### Vollständiger Katalog der eingebetteten Fragmente und Programme

- **3 wiederverwendbare Fragmente (`#include`)**:
  1. `"iluminacion"`: Blinn-Phong (`MAX_LIGHTS = 16`), Schatten (`MAX_SHADOWS = 4`, 2D-PCF 3×3 + Cube-PCF 13 Samples + Normal-Offset-Bias + Randausblendung) und linearer Nebel.
  2. `"resaltado_mascara"`: Vergleich der linearen Distanz im View-Space (Rot = sichtbar, Grün = verdeckt).
  3. `"efecto_comun"`: Standard-Post-Processing-Uniforms und Hilfsfunktionen (`luminancia`, `azar`, `ruido`, `ruidoFractal`, `muestra`, `desenfoque`, `distanciaCentro`, `vineta`, `cuadroCine`).
- **21 integrierte Programme**:
  `malla`, `terreno`, `terreno_profundidad`, `impostor_hornear_albedo`, `impostor_hornear_normal`, `impostor`, `linea`, `sprite`, `particulas`, `ui3d`, `cielo`, `cubemap`, `profundidad`, `profundidad_cubo`, `resaltado_silueta`, `resaltado_silueta2d`, `resaltado_distancia`, `resaltado_borde`, `copia_pantalla`, `hiz_reducir`, `efecto_paso`.
- **Transparenz und benutzerdefinierte Material-Shader**: `"malla"` stellt `uTime`, `uUseTextureAlpha` und `uAlphaCutoff` bereit (`IMaterial::ModoTransparencia`: `Opaco`, `RecorteAlfa` mit `discard`, `Transparente` mit Alpha-Blending und `DepthMask = OFF`). `CacheShadersMaterial` kompiliert benutzerdefinierte `.frag`- und optionale `.vert`-Programme pro Material mit `#include "iluminacion"`, Hot-Reload alle `500 ms`, Fehler-Cache und automatischem Fallback auf `"malla"`.
- **Materialien pro Durchlauf**: Der Objektdurchlauf löst das Material jedes Bereichs einmal pro Objekt auf (`MeshRenderer::resolverMateriales`) und verwendet es für Sortierung, Instanzierung, statischen Batch und Zeichnen; `MeshRenderer` speichert pro Material die GPU-Texturen seiner vier Slots, solange sich weder `IMaterial::revision` (neu bei jedem Setter von `Material` und beim Lesen von der Festplatte) noch die Texturgeneration (Bereinigung oder Wechsel des `TextureManager`) ändert.

### Textur-Einheiten-Zuordnung pro Shader

| Einheit | Shader `"malla"` | Shader `"terreno"` | Post-Processing-Shader (`PasadaEfectos`) |
|---|---|---|---|
| `0` | `uDiffuseTex` | Höhenkarte (`R16`) | `uEscena` (Szenen-FBO) |
| `1` | `uSpecularTex` | Splatmap (`sampler2DArray` `RGBA8`, 4 Schichten/Slice) | Benutzerdefinierte Textur 1 |
| `2` | `uEmissionTex` | Lochkarte (`R8`, `Nearest`) | Benutzerdefinierte Textur 2 |
| `3` | `uNormalTex` | — | Benutzerdefinierte Textur 3 |
| `4..7` | `uShadowMap0..3` (2D `sampler2DShadow`) | `uShadowMap0..3` | Benutzerdefinierte Texturen `4..7` |
| `8..11` | `uShadowCube0..3` (`samplerCube`) | `uShadowCube0..3` | Benutzerdefinierte Texturen `8..11` |
| `12` | — | Albedo-Array der Schichten (`sampler2DArray`, max. 2048 px) | Benutzerdefinierte Textur 12 |
| `13` | — | Datentabelle der Schichten (`cantidad x 3`, `RGBA8`) | Benutzerdefinierte Textur 13 |
| `14` | — | Normal-Array der Schichten (`sampler2DArray`) | Benutzerdefinierte Textur 14 |
| `15` | — | — | Benutzerdefinierte Textur 15 |

---

## 3. Genaue Rendering-Sequenz pro Frame (`SceneRenderer`)

Speicherort: `src/Scenes/GameSceneFrame.cpp`, `src/Rendering/Escena/SceneRenderer*.cpp`.

```mermaid
flowchart TD
    F1["1. GameScene::gameScene()<br/>LightSystem::collectLights() + 3D-Listener synchronisieren + FrameContext"]
    F2["2. SceneRenderer::render() — öffnet CronometroEstadisticas und abrirPasadaEscena()"]
    F3["3. PasadaSombras::ejecutar() (1x pro Frame)<br/>bis zu 4 Schattenwerfer (Dir + Nähe) · stat./dyn. CacheSombras (copyDepthTarget) · Instancing + Schatten-LOD + Terrain"]
    F4["4. dibujarViewportsPrevios()<br/>FBO 400x250 für jedes CameraComponent mit pintar==true (nur mit Editoroberfläche)"]
    F5["5. recogerResaltado() + PasadaEfectos (revisarArchivos 500ms + resolverEfectosComponentes)"]
    F6["6. Routing des Hauptziels<br/>(Effekt-FBO / Panel-FBO / destinoVentana_ für Tiefe / Fenster-FBO)"]

    subgraph PASADA ["7. dibujarEscena(esPasadaPrincipal=true)"]
        P1["7.1 LineRenderer-Setup + Horizont (Difuminado)"]
        P2["7.2 dibujarCielo() (3D): Skybox-Cubemap (LessEqual) oder prozeduraler Himmel (uModoCielo 0..5)"]
        P3["7.3 dibujarGrillaEditor(): adaptives 2D-Raster oder GrillaRenderer (3 Batches: 1px, 2px, Achsen 3px)"]
        P4["7.4 Horizont, Nebel und prepararLucesFrame() in MeshRenderer konfigurieren"]
        P5["7.5 Wireframe aktivieren falls modoMalla"]
        P6["7.6 dibujarGameObjectsConOjo():<br/>Hi-Z start -> DescarteObjetos -> ImpostorRenderer (optional) -> ordenarDibujos -> agruparInstancias<br/>-> CacheLotesEstaticos -> statische Batches zeichnen -> Opake -> Impostoren<br/>-> Hi-Z capture (PBO async) -> Transparente (DepthMask=OFF) -> Markierungen<br/>-> clearDepth + Ebene PrimerPlano -> clearDepth + Ebene Overlay3D"]
        P7["7.7 dibujarTerrenos() (3D): QuadtreeTerreno CDLOD + TerrenoRenderer"]
        P8["7.8 dibujarTilemaps() (aufsteigende Z-Reihenfolge)"]
        P9["7.9 dibujarSprites() (aufsteigende Z-Reihenfolge)"]
        P10["7.10 Wireframe deaktivieren"]
        P11["7.11 dibujarParticulas(): Pass 0 Alpha (hinten->vorne) + Pass 1 Additiv"]
        P12["7.12 dibujarCanvas3D(): Canvas im Modus Kamera und Welt (GeometriaCanvas + SDF ui3d)"]
        P13["7.13 dibujarGuiaEje() (24 Segmente bis zum Horizont, 3px)"]
    end

    F8["8. dibujarResaltado() (falls die Auswahl sichtbar ist)<br/>Silhouette -> horizontale Distanz -> vertikale Kante + Halo / gestrichelt"]
    F9["9. pasadaEfectos_->aplicar() (falls Effekte aktiv)<br/>Komponenten -> Skripte über Ping-Pong intermedia_[0/1]"]
    F10["10. Abschluss: canvasRenderer3D_.finFrame() + cerrarPasadaEscena()"]
    F11["11. Editor/HUD/Gizmo: GUI() + WebUI + UIRenderer + GizmoController + ImGui::Render + Swap"]

    F1 --> F2 --> F3 --> F4 --> F5 --> F6 --> P1
    P1 --> P2 --> P3 --> P4 --> P5 --> P6 --> P7 --> P8 --> P9 --> P10 --> P11 --> P12 --> P13
    P13 --> F8 --> F9 --> F10 --> F11
```

---

## 4. Beleuchtung, Schatten und UV2-Maps (`Iluminacion/`, `Rendering/Sombras/`, `Rendering/LuzHorneada/`)

Speicherort: `Iluminacion/{LightSystem,SeleccionLuces,MatrizLuz}.{h,cpp}`, `Rendering/Sombras/{PasadaSombras,MapaSombras,CacheSombras,UniformsSombras}.{h,cpp}`, `Rendering/LuzHorneada/UvLightmap.{h,cpp}`.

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
    PS->>ML: seleccionarProyectores() (max. 4, Limit ConfigRendimiento::sombras)
    Note over ML: Direktional: matrizDireccionalEnvolvente (Texel-Snapped)<br/>Spot: matrizLuzSpot (Perspektive 2*cutoff+4 Grad)<br/>Punktlicht: matricesCaraCubo (6 Seiten 90 Grad)

    loop Für jeden Slot 0..N-1
        PS->>MS: preparar(slot, resolucion, esCubemap)
        PS->>CS: FirmaSombra berechnen (splitmix64) und vigente() prüfen
        alt Signatur gültig und keine geskinnten Meshes
            PS->>PS: registrarMapaSombraReutilizado(1 oder 6)
        else Shadow-Map(s) neu zeichnen
            loop 1 Seite (2D) oder 6 Seiten (Cube)
                PS->>MS: bindDepthTarget / bindDepthTargetCuboFace
                PS->>MR: intentarRenderSombraInstanciada / intentarRenderSombra (mit LOD)
                PS->>TR: dibujarProfundidad(terreno, matrizLuz)
            end
            PS->>CS: recordar(slot, firma)
        end
    end
    PS->>MR: setSombras(proyectores, cantidad)
```

- **Lichtauswahl pro Objekt (`SeleccionLuces::seleccionar`)**: Überschreitet die Szene `LightSystem::kMaxLights (16)`, summiert `MeshRendererLuces.cpp` die globalen Ambient-Terme in `ambienteTotal_` und wählt ohne Kandidatenlimit für jedes Mesh oder jede Instanzgruppe die 16 Lichter mit der größten `intensidadA(dist - radio) >= 1/256` (direktionale Lichter immer eingeschlossen sowie Kegel-Kugel-Test bei Spotlichtern), wobei `uShadowLightIndex[0..3]` auf die lokale Teilmenge umgemappt wird.
- **Priorität und statisch/dynamischer Schatten-Cache (`PasadaSombras`)**: Bei mehr als 4 Schattenwerfern werden zuerst `Direccional` und dann die nächstgelegenen `Spot`/`Puntual`-Lichter zum Kamerafokus priorisiert; statische Geometrie + Terrains werden in `mapasEstaticos_` (`cacheEstaticas_`) getrennt, direktionale Tiefengrenzen in `8.0f`-m-Schritten quantisiert und rotationsinvariante Hüllkugeln für dynamische Objekte genutzt, sodass die statische Tiefe per `copyDepthTarget` übernommen wird und nur dynamische Meshes darüber neu gezeichnet werden.
- **UV2-Maps (`UvLightmap`)**: erzeugt überlappungsfreies Packing auf der CPU mittels `xatlas`, berechnet `firmaMalla` (64-Bit-FNV-1a) und speichert im binären Cache `"FUV2"` v1.

---

## 5. Sichtbarkeit, LOD, Cluster, Instancing, `LoteEstatico` und Hi-Z-Okklusion

Speicherort: `Rendering/Escena/{DescarteObjetos,OrdenDibujo,LoteEstatico,OclusionHiZ,PiramideProfundidad}.{h,cpp}`, `Rendering/Mallas/{NivelesDetalle,Clusteres,MeshRenderer*}.{h,cpp}`.

```mermaid
flowchart TD
    OBJ["Objekt mit Model (capaDibujo == 0)"]
    C1{"1. DescarteObjetos<br/>Frustum (6 Ebenen) -> Distanz -> Min.-Größe px"}
    C2{"2. OclusionHiZ::tapada(AABB)<br/>PiramideProfundidad (vorheriger Frame,<br/>Delta Pos <= 1m und Winkel <= 10 Grad)"}
    LOD["3. NivelesDetalle::elegirNivelDetalle()<br/>meshoptimizer: >=0.25 LOD0, >=0.12 LOD1, >=0.06 LOD2, Rest LOD3"]
    SORT["4. ordenarDibujos()<br/>Opake (log2-Distanzbereich -> Material -> vorne->hinten)<br/>Transparente am Ende (hinten->vorne)"]
    INST{"5. agruparInstancias()<br/>(Mesh, firmaMateriales, gespiegelt, LOD)<br/>grupo.size() >= 2?"}
    DRAW_I["renderMeshInstanciada()<br/>glDrawElementsInstanced (Attribs 7..10)"]
    BATCH{"6. LoteEstatico (cfg.loteEstatico)<br/>opak, LOD 0, <=8192 Dreiecke, ohne Skinning,<br/>ohne Animator/Skript/dynamischen RigidBody,<br/>Bucket (24m-XZ-Zelle, firmaMaterial, Priorität, Flags) >= 2"}
    DRAW_B["CacheLotesEstaticos::construir()<br/>hornearLoteEstatico (max. 65535 Vertices) + FNV-1a-Cache<br/>Zeichnen mit uModel = Identität"]
    CLUST{"7. Cluster (cfg.clusteres)<br/>LOD 0 und Dreiecke >= clusteresMinTriangulos?"}
    DRAW_C["dibujarRecortado()<br/>Culling pro Meshlet (Frustum+Rand, Normalenkegel, Hi-Z)<br/>juntarRangosAcotados(<=32) + glMultiDrawElements"]
    DRAW_S["intentarRenderMesh()<br/>direktes Zeichnen pro Sub-Mesh"]
    HIZ_CAP["8. Vor dem ersten transparenten Objekt:<br/>OclusionHiZ::capturar() -> Shader hiz_reducir (256px)<br/>-> 24-Bit-RGB-Packing -> asynchrones PBO-Auslesen"]

    OBJ --> C1
    C1 -->|"Verworfen"| DROP["registrarDescarte(Frustum/Distancia/Tamano)"]
    C1 -->|"Sichtbar"| C2
    C2 -->|"Verdeckt und nicht ausgewählt"| DROP2["registrarDescarte(Oclusion)"]
    C2 -->|"Sichtbar"| LOD --> SORT --> INST
    INST -->|"Ja"| DRAW_I
    INST -->|"Nein"| BATCH
    BATCH -->|"Berechtigt und >= 2"| DRAW_B
    BATCH -->|"Nein"| CLUST
    CLUST -->|"Ja"| DRAW_C
    CLUST -->|"Nein"| DRAW_S
    DRAW_B --> HIZ_CAP
    DRAW_I --> HIZ_CAP
    DRAW_C --> HIZ_CAP
    DRAW_S --> HIZ_CAP
```

### Zentrale technische Details jeder Optimierung
- **`LoteEstatico` (`Rendering/Escena/LoteEstatico.{h,cpp}`)**:
  - Gruppiert statische Sub-Meshes verschiedener Meshes mit derselben `(celdaX, celdaZ)` (Zelle von `24.0f` m), `firmaMaterial`, `prioridadRender`, `flagsAtributos` (UVs, Tangenten, UVs2) und `particion` (Limit `65535` Vertices pro Batch).
  - Transformiert Vertices (`M * p`), Normalen (`transpose(inverse(M3)) * n`) und Tangenten/Bitangenten (`M3 * t/b`) in den Weltkoordinatenraum; bei `det(M3) < 0` wird die Reihenfolge `(tri[1], tri[2])` invertiert, um die Vorderseite bei `uModel = Identität` beizubehalten.
  - Berechnet `huellaPiezasLote` (64-Bit-FNV-1a über IDs, `mesh->idInstancia`, Bereiche, Signatur und Matrix). Solange diese unverändert bleibt, werden `Mesh` und `MeshGPU` ohne Neubau oder erneuten VBO-Upload wiederverwendet; ungenutzte Einträge werden nach `120` Frames verworfen und über `MeshRenderer::descartarMallaGpu()` gemeldet.
  - Jede Ansicht hat ihren eigenen Cache (`CacheLotesPorVista`): der Hauptdurchlauf und die Vorschau jeder Kamera, weil jede mit ihrer Kamera aussortiert und andere Teile sieht, sodass zwei Ansichten derselben Zelle und desselben Materials den Batch nicht in jedem Frame neu backen. Der Cache einer Vorschau, die im Frame nicht gezeichnet wurde, wird samt ihren `MeshGPU` verdrängt.
- **`Clusteres` (`Rendering/Mallas/Clusteres.{h,cpp}`)**:
  - Erzeugt Meshlets mit `meshoptimizer` (`64` Vertices / `124` Dreiecke oder Feinmodus `32`/`32`), bewertet die Sichtbarkeit mit Guard-Band (`margenFrustum = 0.15f`) + Nahbereichs-Vorladen (`radioCercano = 2.5f`), Normalenkegel und Hi-Z; erreichen die sichtbaren Indizes `>= 95 %` des Bereichs, wird der gesamte Bereich in einem einzigen Draw-Call gezeichnet.
- **`OclusionHiZ` (`OclusionHiZ.{h,cpp}` + `PiramideProfundidad.{h,cpp}`)**:
  - Reduziert die Tiefentextur mit `hiz_reducir` auf `256 px` Breite, packt 24-Bit-Tiefe mit konservativer Aufrundung (`+1`), baut eine Maximum-Mip-Pyramide auf der CPU auf und prüft jede AABB auf der Mip-Stufe, die höchstens `4×4` Texel abdeckt.
- **Optionale 3D-Impostoren (`Impostor.{h,cpp}` + `ImpostorRenderer.{h,cpp}` + `ShaderImpostor.h`)**:
  - Global gesteuert über `ConfigRendimiento::Calidad` (`impostores`, `fraccionImpostor`, `resolucionImpostor`, `vistasImpostor`) und pro Objekt über `Model::ModoImpostor` (`Automatico`, `Siempre`, `Nunca`).
  - Bäckt orthografische Ansichten auf der GPU mit transparentem Hintergrund in zwei `RGBA8`-FBOs (Albedo mit Alphakanal + Normal-Map im Tangentenraum), verwaltet bis zu `64` LRU-Atlanten nach `(malla, firmaMaterial, resolucion, vistas)` und zeichnet instanziierte zylindrische 2-Dreiecks-Billboards mit dynamischer Beleuchtung und Schatten; fällt bei FBO-Fehlern oder steilen Zenitwinkeln automatisch auf das echte 3D-Mesh zurück.
- **Dynamische Meshes (`Mesh::revisionGeometria > 0`)**:
  - `Model::habilitarMallaDinamica()` klont das geteilte Mesh mit neuer `idInstancia` und `revisionGeometria >= 1`, ohne den `AssetManager` zu verändern; dynamische Meshes werden von `LoteEstatico`, Instancing, LOD, Clustern und Impostoren ausgeschlossen, und `MeshRenderer::obtenerGpu` lädt `MeshGPU` neu hoch und invalidiert lokale Bounds, sobald `revisionGeometria` steigt.

---

## 6. CDLOD-Terrain, 2D, Partikel, 3D-SDF-Canvas, Hervorhebung, Post-Processing und Telemetrie

- **CDLOD-Terrain (`Rendering/Terreno/`)**:
  - `QuadtreeTerreno` wählt sichtbare Knoten über dem `(2^n + 1)`-Gitter mit `kCeldasGrilla = 32` und Strugar-Geomorphing (`kInicioMorph = 0.66f`) aus und zeichnet einzelne Quadranten über Indexbereiche auf einem einzigen `33×33`-Mesh.
  - `TerrenoRenderer` wendet bei Pinselbearbeitung partielle Aktualisierungen (`subirRegion`, `subirPinturaRegion`) an, nutzt triplanares Texturing mit stochastischem Anti-Tiling (`textureGrad`) und gibt Caches nach `120` ungenutzten Frames frei.
  - Mit Instanzierung im Backend und ohne Lichter pro Knoten gehen aufeinanderfolgende Knoten mit gleichem Indexbereich (der ganze Knoten oder derselbe Quadrant) in einen einzigen instanzierten Aufruf, mit `uNodo` und `uMorph` jeder Kopie in den Spalten 0 und 1 der Attribute `7..10`; nur aufeinanderfolgende Knoten werden zusammengefasst, daher entspricht die Rasterreihenfolge der Auswahl. Der Tiefendurchlauf macht dasselbe; ohne Instanzierung werden sie einzeln gezeichnet.
- **2D (`SpriteRenderer`, `TilemapRenderer`)**: teilen sich den Shader `"sprite"`, sortiert nach aufsteigendem Welt-`Z` mit aktivem Alpha-Blending und `DepthMask = OFF`. `TilemapRenderer` bäckt ein einziges GPU-Mesh pro Tilemap-`id` und baut es nur bei Änderung von `revision` neu auf. Aufeinanderfolgende Sprites mit gleicher Textur, Filter, Bereich und Tönung (`agruparSpritesContiguos`) werden in einem einzigen instanzierten Aufruf gezeichnet (Attribute `7..10`, `uInstanciado = 1`), der die Rasterreihenfolge beibehält; ohne Instanzierung einzeln.
- **Partikel (`ParticulasRenderer`)**: ein `GpuParticulasBatch` pro `const PerfilParticula*`; Pass 0 mit Alpha-Blending, sortiert von hinten nach vorne nach View-Space-Z, und Pass 1 mit additivem Blending (`BlendMode::Additive`) auf kameraausgerichteten Billboards. Die Gruppen werden aus den Profil- und eigenen Pfadindizes gebildet, die jedes Partikel in den Tabellen von `SistemaParticulas` speichert, und nach Profiladresse und Pfad sortiert gezeichnet.
- **3D-SDF-Canvas (`CanvasRenderer3D`, `AtlasFuente`, `GeometriaCanvas`)**: `AtlasFuente` erzeugt einen einkanaligen SDF-Atlas (`1024 px` breit, Kontur `128`) mit `stb_truetype` aus `NotoSans-Regular.ttf`; `GeometriaCanvas` fasst zusammenhängende Abschnitte (`Color`, `Imagen`, `Texto`) zu Quads auf `PlanoCanvas` zusammen, die mit `"ui3d"` (`fwidth`-Smoothstep bei `0.5`) gezeichnet werden.
- **Auswahl-Hervorhebung (`ResaltadoSeleccion` + `SceneRendererResaltado.cpp`)**: 3 Passes in Hilfs-Render-Targets (`resaltado_silueta`/`resaltado_silueta2d` → horizontales `resaltado_distancia` → vertikales `resaltado_borde` mit sichtbarem Außen-Halo und gestricheltem diagonalem Umriss bei verdecktem Objekt).
- **Post-Processing (`PasadaEfectos` + `EfectosPantalla` + `ResolucionEfectos` + `ReflexionUniforms`)**:
  - Löst `EfectoPantalla`-Komponenten auf (nach `Zona`-Volumen mit `distanciaMezcla` oder nach `Camara`, dedupliziert nach Priorität/Intensität) und hängt dynamische Skript-Effekte (`EfectosPantalla::global()`) an.
  - Prüft alle `500 ms` auf Änderungen an `.frag`/`.glsl`-Dateien und reflektiert benutzerdefinierte `uniform`-Variablen automatisch (`float`, `vec2`, `vec3`, `vec4`, `ColorRGBA`, `sampler2D`).
  - Führt die Kette im Ping-Pong-Verfahren über `intermedia_[0/1]` bis zum Endziel aus.
- **Materialvorschau (`PreviewMaterial`)**: bis zu `16` Render-Targets à `128×128` mit eigenem `MeshRenderer` und Kugel `Primitivas3D::esferaUV(24, 32, 1.0f)`.
- **Telemetrie (`EstadisticasCuadro`)**: gleitendes `60`-Frame-Fenster in `Rendering::Estadisticas::global()`, das Szenen-Passes (`abrirPasadaEscena`) von Vorschauen/Werkstätten (`llamadasDibujoOtros`) trennt, einschließlich `lotesEstaticos`, `objetosEnLoteEstatico`, `impostoresDibujados`, `impostoresHorneados`, `instancias`, `clusteres`, `descartados[4]`, `mapasSombra`, `mapasSombraReutilizados`, `mapasSombraEstaticosReutilizados`, `msDibujo`, `msFisica` und `msCuadro`.
