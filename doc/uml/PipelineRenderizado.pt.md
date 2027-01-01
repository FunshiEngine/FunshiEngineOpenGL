# Pipeline de Renderização — FunshiEngineOpenGL

[Español](PipelineRenderizado.md) · [English](PipelineRenderizado.en.md) · **Português** · [Русский](PipelineRenderizado.ru.md) · [Deutsch](PipelineRenderizado.de.md) · [日本語](PipelineRenderizado.ja.md)

Documentação técnica detalhada passo a passo do subsistema gráfico (`Rendering/`, `Iluminacion/`), desde o backend OpenGL 3.3/4.3 Core e OpenGL ES 3.0 até cada passagem de quadro, shaders, sombras, visibilidade, `LoteEstatico`, clusters, Hi-Z, terreno CDLOD, 2D, partículas, Canvas 3D SDF e pós-processamento.

---

## 1. Backend Gráfico (`Rendering/Backend/`)

Localização: `CacheEstadoGL.{h,cpp}`, `IRenderBackend.h`, `OpenGL3Backend.{h,cpp}`, `OpenGL3Backend{Arreglos,Estado,Lectura,Targets,Texturas}.cpp`, `GLFuncs.h`, `CapacidadesGrafico.h`.

Convenções de relacionamentos: `<|--` herança, `<|..` implementação de interface, `*--` composição (propriedade), `o--` agregação, `-->` associação/uso, `..>` dependência (uso sem propriedade).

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

- **Identificadores**: cada recurso GPU é exposto aos renderers como `Handle` (`uint64_t`), chave dos mapas de `OpenGL3Backend`.
- **`GpuMesh`**: VAO + 8 VBO/EBO; a instanciação usa ainda `vboInstancias_`, compartilhado entre desenhos.
- **`GpuLineBatch`** e **`GpuParticulasBatch`**: VAO + um VBO intercalado sem EBO (12 e 9 floats por vértice); `CanvasRenderer3D` reutiliza o formato de `GpuParticulasBatch`.
- **`GpuTarget`**: FBO com cor `RGBA8` e profundidade `GL_DEPTH_COMPONENT24` legível como textura. **`GpuDepthTarget`** (mapa 2D com PCF por hardware) e **`GpuDepthCuboTarget`** (cubemap de 6 faces com um FBO compartilhado) têm apenas profundidade.
- **`lecturas_`**: anel de 3 `LecturaColor` (PBO + fence `GLsync`).
- **`vaoPantallaCompleta_`**: VAO sem atributos que `drawFullscreenTriangle()` vincula.
- **`GLFuncs`**: carregamento dinâmico de ponteiros com `glfwGetProcAddress` no desktop, ou ligação direta a GLES3/EGL com `FUNSHI_GLES3`/Android.

### Disposição exata de atributos de vértice (VAO)

| Recurso | Atributos de vértice | Formato / Uso |
|---|---|---|
| `GpuMesh` (`createMesh`) | `0`: pos (`vec3`), `1`: normal (`vec3`), `2`: UV (`vec2`), `3`: tangente (`vec3`), `4`: bitangente (`vec3`), `5`: `boneIds` (`vec4` float), `6`: `boneWeights` (`vec4`), EBO `GL_UNSIGNED_INT` | Malhas 3D (`MeshGPU`), skinning de até 100 ossos e LODs concatenados no mesmo EBO |
| Instanciação (`drawMeshInstanced`) | `7..10`: 4 colunas `vec4` de matriz `mat4` (`divisor = 1`) em `vboInstancias_` (`GL_STREAM_DRAW`) | Restaurado para `divisor = 0` e desabilitado após `glDrawElementsInstanced` |
| `GpuLineBatch` (`LineBuilder`) | `0`: início (`vec3`), `1`: fim (`vec3`), `2`: lado (`float`), `3`: comprimento (`float`), `4`: RGBA (`vec4`) | 12 floats/vértice, 6 vértices/segmento |
| `GpuParticulasBatch` (`ParticulasBuilder` / `CanvasRenderer3D`) | `0`: pos (`vec3`), `1`: UV (`vec2`), `2`: RGBA (`vec4`) | 9 floats/vértice, quads sem EBO |

### Gerenciamento de estado, leitura assíncrona e GLES3
- **Blend separado (`aplicarBlend`)**: `Alpha` usa `glBlendFuncSeparate(SRC_ALPHA, ONE_MINUS_SRC_ALPHA, ONE, ONE_MINUS_SRC_ALPHA)` e `Additive` usa `(SRC_ALPHA, ONE, ZERO, ONE)` para preservar o canal alfa `1.0` em FBOs exibidos no ImGui.
- **Cache de estado GL (`CacheEstadoGL`)**: o backend anota o programa em uso, a mescla e sua função, o teste e a máscara de profundidade, o deslocamento de polígonos e a textura de cada (unidade, alvo), e só chama GL quando o valor muda. As criações e envios de texturas que vinculam na unidade ativa passam pelo cache; apagar uma textura ou um programa torna seu nome desconhecido. É invalidado em `init()`, em `applyBaseState()` e com `invalidarEstadoCacheado()` após o desenho do ImGui no editor, no jogo exportado e no Android. `drawMesh` volta a vincular o EBO em cada desenho.
- **Texturas**: suporta `RGBA8`, `R8` e `R16` (no GLES3/Android, `R16` é promovido para `GL_R32F`), `GL_TEXTURE_2D_ARRAY` e `GL_TEXTURE_CUBE_MAP`.
- **Leitura assíncrona (`OpenGL3BackendLectura.cpp`)**: anel de 3 slots `GL_PIXEL_PACK_BUFFER` + `glFenceSync` consultados de forma não bloqueante (`glClientWaitSync(..., 0, 0)`) para alimentar `OclusionHiZ` sem bloquear a GPU.
- **Estado e cópias de profundidade**: `clearScreenRgba(rgba)` limpa FBOs com canal alfa arbitrário (baking de impostores) e `copyDepthTarget(origen, destino, cara)` copia buffers de profundidade via `glBlitFramebuffer(..., GL_DEPTH_BUFFER_BIT, GL_NEAREST)` para reutilizar mapas de sombra estáticos sem consumir unidades de textura extras.
- **Disponibilidade (`GLFuncs::available()`)**: retorna `GLFuncs::inicializado`, que `GLFuncs::init()` define como `true` apenas quando todos os ponteiros obrigatórios foram resolvidos (shaders, programas, uniforms, texturas, VAO e VBO); `instanciadoDisponible()` e `lecturaAsincronaDisponible()` exigem também as suas funções opcionais.
- **Telemetria**: cada chamada de desenho atualiza `Rendering::Estadisticas::global().registrarDibujo(1, triangulos)` (e `registrarInstancias()` na instanciação).

---

## 2. Sistema de Shaders e Mapa de Unidades de Textura (`Rendering/Shaders/`)

Localização: `GestorShaders.{h,cpp}`, `PreprocesadorShaders.{h,cpp}`, `AdaptadorGlslEs3.h`, `ShaderProgram.{h,cpp}`, `Shader{Malla,Terreno,Impostor,Lineas,2D,UI3D,Cielo,Sombras,Resaltado,Oclusion,Efectos}.h`, `Rendering/Mallas/CacheShadersMaterial.{h,cpp}`.

```mermaid
flowchart LR
    SRC["GLSL embutido / .frag em disco"] --> PRE["PreprocesadorShaders::preprocesar()<br/>resolve #include (profundidade máx. 16,<br/>detecta ciclos, emite #line)"]
    PRE --> ES3["AdaptadorGlslEs3::adaptar()<br/>(em FUNSHI_GLES3 / Android:<br/>#version 300 es + precision highp)"]
    ES3 --> COMP["IRenderBackend::createProgram()"]
    COMP --> SP["ShaderProgram<br/>cache de uniformLocation sem strings temporárias +<br/>tabelas de uniforms indexados +<br/>deduplicação de valores (até 1024 locations)"]
    SP --> GS["GestorShaders (cache por nome)"]
```

### Catálogo completo de fragmentos e programas embutidos

- **3 fragmentos reutilizáveis (`#include`)**:
  1. `"iluminacion"`: Blinn-Phong (`MAX_LIGHTS = 16`), sombras (`MAX_SHADOWS = 4`, 2D PCF 3×3 + cubo PCF 13 amostras + viés normal-offset + atenuação de borda) e névoa linear.
  2. `"resaltado_mascara"`: comparação de distância linear no espaço de visão (vermelho = visível, verde = ocluído).
  3. `"efecto_comun"`: uniforms padrão de pós-processamento e utilitários (`luminancia`, `azar`, `ruido`, `ruidoFractal`, `muestra`, `desenfoque`, `distanciaCentro`, `vineta`, `cuadroCine`).
- **21 programas integrados**:
  `malla`, `terreno`, `terreno_profundidad`, `impostor_hornear_albedo`, `impostor_hornear_normal`, `impostor`, `linea`, `sprite`, `particulas`, `ui3d`, `cielo`, `cubemap`, `profundidad`, `profundidad_cubo`, `resaltado_silueta`, `resaltado_silueta2d`, `resaltado_distancia`, `resaltado_borde`, `copia_pantalla`, `hiz_reducir`, `efecto_paso`.
- **Transparência e shaders personalizados por material**: `"malla"` expõe `uTime`, `uUseTextureAlpha` e `uAlphaCutoff` (`IMaterial::ModoTransparencia`: `Opaco`, `RecorteAlfa` com `discard`, `Transparente` com mistura alfa e `DepthMask = OFF`). `CacheShadersMaterial` compila programas `.frag` e `.vert` opcionais por material suportando `#include "iluminacion"`, recarga a quente a cada `500 ms`, cache de erros e fallback automático para `"malla"`.
- **Materiais por passada**: a passada de objetos resolve uma vez por objeto o material de cada região (`MeshRenderer::resolverMateriales`) e o usa para a ordem, o instanciamento, o lote estático e o desenho; `MeshRenderer` guarda por material as texturas na GPU de seus quatro slots enquanto não mudarem `IMaterial::revision` (nova a cada setter de `Material` e ao lê-lo do disco) nem a geração de texturas (purga ou troca de `TextureManager`).

### Mapa de unidades de textura por shader

| Unidade | Shader `"malla"` | Shader `"terreno"` | Shader pós-processamento (`PasadaEfectos`) |
|---|---|---|---|
| `0` | `uDiffuseTex` | Mapa de alturas (`R16`) | `uEscena` (FBO da cena) |
| `1` | `uSpecularTex` | Splatmap (`sampler2DArray` `RGBA8`, 4 camadas/slice) | Textura personalizada 1 |
| `2` | `uEmissionTex` | Mapa de buracos (`R8`, `Nearest`) | Textura personalizada 2 |
| `3` | `uNormalTex` | — | Textura personalizada 3 |
| `4..7` | `uShadowMap0..3` (2D `sampler2DShadow`) | `uShadowMap0..3` | Texturas personalizadas `4..7` |
| `8..11` | `uShadowCube0..3` (`samplerCube`) | `uShadowCube0..3` | Texturas personalizadas `8..11` |
| `12` | — | Array de albedos de camadas (`sampler2DArray`, máx. 2048 px) | Textura personalizada 12 |
| `13` | — | Tabela de dados de camadas (`cantidad x 3`, `RGBA8`) | Textura personalizada 13 |
| `14` | — | Array de normais de camadas (`sampler2DArray`) | Textura personalizada 14 |
| `15` | — | — | Textura personalizada 15 |

---

## 3. Sequência Exata de Renderização por Quadro (`SceneRenderer`)

Localização: `src/Scenes/GameSceneFrame.cpp`, `src/Rendering/Escena/SceneRenderer*.cpp`.

```mermaid
flowchart TD
    F1["1. GameScene::gameScene()<br/>LightSystem::collectLights() + sincronizar listener 3D + FrameContext"]
    F2["2. SceneRenderer::render() — abre CronometroEstadisticas e abrirPasadaEscena()"]
    F3["3. PasadaSombras::ejecutar() (1 vez por quadro)<br/>até 4 projetores (dir + proximidade) · CacheSombras estático/dinâmico (copyDepthTarget) · instanciacao + LOD sombras + terreno"]
    F4["4. dibujarViewportsPrevios()<br/>FBO 400x250 para cada CameraComponent com pintar==true (apenas com interface do editor)"]
    F5["5. recogerResaltado() + PasadaEfectos (revisarArchivos 500ms + resolverEfectosComponentes)"]
    F6["6. Roteamento do destino principal<br/>(FBO efeitos / FBO painel / destinoVentana_ para profundidade / FBO janela)"]

    subgraph PASADA ["7. dibujarEscena(esPasadaPrincipal=true)"]
        P1["7.1 LineRenderer setup + Horizonte (Difuminado)"]
        P2["7.2 dibujarCielo() (3D): Skybox cubemap (LessEqual) ou ceu procedural (uModoCielo 0..5)"]
        P3["7.3 dibujarGrillaEditor(): 2D adaptativa ou GrillaRenderer (3 batches: 1px, 2px, eixos 3px)"]
        P4["7.4 Configurar horizonte, nevoa e prepararLucesFrame() em MeshRenderer"]
        P5["7.5 Ativar wireframe se modoMalla"]
        P6["7.6 dibujarGameObjectsConOjo():<br/>Hi-Z start -> DescarteObjetos -> ImpostorRenderer (opcional) -> ordenarDibujos -> agruparInstancias<br/>-> CacheLotesEstaticos -> desenhar lotes estáticos -> desenhar opacos -> desenhar impostores<br/>-> Hi-Z capture (PBO async) -> desenhar transparentes (DepthMask=OFF) -> marcadores<br/>-> clearDepth + camada PrimerPlano -> clearDepth + camada Overlay3D"]
        P7["7.7 dibujarTerrenos() (3D): QuadtreeTerreno CDLOD + TerrenoRenderer"]
        P8["7.8 dibujarTilemaps() (ordem Z crescente)"]
        P9["7.9 dibujarSprites() (ordem Z crescente)"]
        P10["7.10 Desativar wireframe"]
        P11["7.11 dibujarParticulas(): passagem 0 alfa (trás->frente) + passagem 1 aditiva"]
        P12["7.12 dibujarCanvas3D(): Canvas nos modos Câmera e Mundo (GeometriaCanvas + SDF ui3d)"]
        P13["7.13 dibujarGuiaEje() (24 segmentos ate o horizonte, 3px)"]
    end

    F8["8. dibujarResaltado() (se a seleção estiver visível)<br/>silhueta -> distancia horizontal -> borda vertical + halo / pontilhado"]
    F9["9. pasadaEfectos_->aplicar() (se efeitos ativos)<br/>componentes -> scripts via ping-pong intermedia_[0/1]"]
    F10["10. Encerramento: canvasRenderer3D_.finFrame() + cerrarPasadaEscena()"]
    F11["11. Editor/HUD/Gizmo: GUI() + WebUI + UIRenderer + GizmoController + ImGui::Render + Swap"]

    F1 --> F2 --> F3 --> F4 --> F5 --> F6 --> P1
    P1 --> P2 --> P3 --> P4 --> P5 --> P6 --> P7 --> P8 --> P9 --> P10 --> P11 --> P12 --> P13
    P13 --> F8 --> F9 --> F10 --> F11
```

---

## 4. Iluminação, Sombras e Mapas UV2 (`Iluminacion/`, `Rendering/Sombras/`, `Rendering/LuzHorneada/`)

Localização: `Iluminacion/{LightSystem,SeleccionLuces,MatrizLuz}.{h,cpp}`, `Rendering/Sombras/{PasadaSombras,MapaSombras,CacheSombras,UniformsSombras}.{h,cpp}`, `Rendering/LuzHorneada/UvLightmap.{h,cpp}`.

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
    PS->>ML: seleccionarProyectores() (máx. 4, limite ConfigRendimiento::sombras)
    Note over ML: Direcional: matrizDireccionalEnvolvente (texel-snapped)<br/>Spot: matrizLuzSpot (perspectiva 2*cutoff+4 deg)<br/>Pontual: matricesCaraCubo (6 faces 90 deg)

    loop Para cada slot 0..N-1
        PS->>MS: preparar(slot, resolucion, esCubemap)
        PS->>CS: calcular FirmaSombra (splitmix64) e consultar vigente()
        alt Assinatura vigente e sem malhas com skinning
            PS->>PS: registrarMapaSombraReutilizado(1 ou 6)
        else Redesenhar mapa(s)
            loop 1 face (2D) ou 6 faces (Cubo)
                PS->>MS: bindDepthTarget / bindDepthTargetCuboFace
                PS->>MR: intentarRenderSombraInstanciada / intentarRenderSombra (com LOD)
                PS->>TR: dibujarProfundidad(terreno, matrizLuz)
            end
            PS->>CS: recordar(slot, firma)
        end
    end
    PS->>MR: setSombras(proyectores, cantidad)
```

- **Seleção de luzes por objeto (`SeleccionLuces::seleccionar`)**: quando a cena excede `LightSystem::kMaxLights (16)`, `MeshRendererLuces.cpp` soma os termos ambientais globais em `ambienteTotal_` e escolhe sem limite de candidatas as 16 luzes com maior `intensidadA(dist - radio) >= 1/256` por malha ou grupo instanciado (incluindo sempre direcionais e testando cone-esfera em spots), remapeando `uShadowLightIndex[0..3]` para o subconjunto local.
- **Prioridade e cache estático/dinâmico de sombras (`PasadaSombras`)**: com mais de 4 luzes projetoras prioriza `Direccional` e depois as `Spot`/`Puntual` mais próximas do foco da câmera; separa geometria estática + terrenos em `mapasEstaticos_` (`cacheEstaticas_`), quantiza a profundidade direcional em passos de `8.0f` m e usa esferas envolventes invariantes à rotação para objetos dinâmicos, copiando a profundidade estática via `copyDepthTarget` e redesenhando por cima apenas os objetos dinâmicos.
- **Mapas UV2 (`UvLightmap`)**: gera empacotamento sem sobreposição em CPU via `xatlas`, calcula `firmaMalla` (FNV-1a 64 bits) e persiste em cache binário `"FUV2"` v1.

---

## 5. Visibilidade, LOD, Clusters, Instanciação, `LoteEstatico` e Oclusão Hi-Z

Localização: `Rendering/Escena/{DescarteObjetos,OrdenDibujo,LoteEstatico,OclusionHiZ,PiramideProfundidad}.{h,cpp}`, `Rendering/Mallas/{NivelesDetalle,Clusteres,MeshRenderer*}.{h,cpp}`.

```mermaid
flowchart TD
    OBJ["Objeto com Model (capaDibujo == 0)"]
    C1{"1. DescarteObjetos<br/>Frustum (6 planos) -> Distancia -> Tamanho mín. px"}
    C2{"2. OclusionHiZ::tapada(AABB)<br/>PiramideProfundidad (quadro anterior,<br/>delta pos <= 1m e ang <= 10 deg)"}
    LOD["3. NivelesDetalle::elegirNivelDetalle()<br/>meshoptimizer: >=0.25 LOD0, >=0.12 LOD1, >=0.06 LOD2, resto LOD3"]
    SORT["4. ordenarDibujos()<br/>Opacos (faixa log2 dist -> material -> frente->trás)<br/>Transparentes ao final (trás->frente)"]
    INST{"5. agruparInstancias()<br/>(malha, firmaMateriales, espelhada, LOD)<br/>grupo.size() >= 2?"}
    DRAW_I["renderMeshInstanciada()<br/>glDrawElementsInstanced (attribs 7..10)"]
    BATCH{"6. LoteEstatico (cfg.loteEstatico)<br/>opaco, LOD 0, <=8192 tris, sem skinning,<br/>sem animador/script/RigidBody dinâmico,<br/>bucket (célula 24m XZ, firmaMaterial, prioridade, flags) >= 2"}
    DRAW_B["CacheLotesEstaticos::construir()<br/>hornearLoteEstatico (máx. 65535 vértices) + cache FNV-1a<br/>desenhar com uModel = Identidade"]
    CLUST{"7. Clusters (cfg.clusteres)<br/>LOD 0 e tris >= clusteresMinTriangulos?"}
    DRAW_C["dibujarRecortado()<br/>culling por meshlet (frustum+margem, cone normal, Hi-Z)<br/>juntarRangosAcotados(<=32) + glMultiDrawElements"]
    DRAW_S["intentarRenderMesh()<br/>desenho direto por submalha"]
    HIZ_CAP["8. Antes do primeiro transparente:<br/>OclusionHiZ::capturar() -> shader hiz_reducir (256px)<br/>-> empacotar 24-bit RGB -> PBO leitura assíncrona"]

    OBJ --> C1
    C1 -->|"Descartado"| DROP["registrarDescarte(Frustum/Distancia/Tamano)"]
    C1 -->|"Visível"| C2
    C2 -->|"Tapado e não selecionado"| DROP2["registrarDescarte(Oclusion)"]
    C2 -->|"Visível"| LOD --> SORT --> INST
    INST -->|"Sim"| DRAW_I
    INST -->|"Não"| BATCH
    BATCH -->|"Elegível e >= 2"| DRAW_B
    BATCH -->|"Não"| CLUST
    CLUST -->|"Sim"| DRAW_C
    CLUST -->|"Não"| DRAW_S
    DRAW_B --> HIZ_CAP
    DRAW_I --> HIZ_CAP
    DRAW_C --> HIZ_CAP
    DRAW_S --> HIZ_CAP
```

### Detalhes técnicos principais de cada otimização
- **`LoteEstatico` (`Rendering/Escena/LoteEstatico.{h,cpp}`)**:
  - Agrupa submalhas estáticas de malhas distintas com igual `(celdaX, celdaZ)` (célula de `24.0f` m), `firmaMaterial`, `prioridadRender`, `flagsAtributos` (UVs, tangentes, UVs2) e `particion` (limite de `65535` vértices por lote).
  - Transforma vértices (`M * p`), normais (`transpose(inverse(M3)) * n`) e tangentes/bitangentes (`M3 * t/b`) para o espaço de mundo; se `det(M3) < 0`, inverte a ordem `(tri[1], tri[2])` para manter a face frontal com `uModel = Identidade`.
  - Calcula `huellaPiezasLote` (FNV-1a 64 bits sobre IDs, `mesh->idInstancia`, intervalos, assinatura e matriz). Enquanto não mudar, reutiliza a `Mesh` e sua `MeshGPU` sem reconstruir nem reenviar VBOs; descarta entradas após `120` quadros sem uso notificando `MeshRenderer::descartarMallaGpu()`.
  - Cada vista tem seu cache (`CacheLotesPorVista`): a passada principal e a pré-visualização de cada câmera, porque cada uma descarta com sua câmera e vê outras peças, assim duas vistas da mesma célula e material não voltam a assar o lote a cada quadro. O cache de uma pré-visualização que não foi desenhada no quadro é despejado com suas `MeshGPU`.
- **`Clusteres` (`Rendering/Mallas/Clusteres.{h,cpp}`)**:
  - Constrói meshlets com `meshoptimizer` (`64` vértices / `124` triângulos ou modo fino `32`/`32`), avalia visibilidade com banda de guarda (`margenFrustum = 0.15f`) + pré-carregamento próximo (`radioCercano = 2.5f`), cone de normais e Hi-Z; se os índices visíveis atingirem `>= 95%` da região, desenha a região completa em uma única chamada.
- **`OclusionHiZ` (`OclusionHiZ.{h,cpp}` + `PiramideProfundidad.{h,cpp}`)**:
  - Reduz a textura de profundidade para `256 px` de largura com `hiz_reducir` empacotando profundidade de 24 bits com arredondamento conservador para cima (`+1`), constrói uma pirâmide mip de máximos em CPU e testa cada AABB no nível mip que cobre no máximo `4×4` texels.
- **Impostores 3D opcionais (`Impostor.{h,cpp}` + `ImpostorRenderer.{h,cpp}` + `ShaderImpostor.h`)**:
  - Controlados globalmente em `ConfigRendimiento::Calidad` (`impostores`, `fraccionImpostor`, `resolucionImpostor`, `vistasImpostor`) e por objeto em `Model::ModoImpostor` (`Automatico`, `Siempre`, `Nunca`).
  - Faz baking em GPU de vistas ortográficas com fundo transparente em dois FBOs `RGBA8` (albedo com canal alfa + mapa de normais em espaço tangente), mantém cache LRU de até `64` atlas por `(malla, firmaMaterial, resolucion, vistas)` e desenha billboards cilíndricos de 2 triângulos instanciados com iluminação e sombras dinâmicas; cai automaticamente para a malha 3D original em caso de falha de FBO ou ângulos zenitais.
- **Malhas dinâmicas (`Mesh::revisionGeometria > 0`)**:
  - `Model::habilitarMallaDinamica()` clona a malha compartilhada com novo `idInstancia` e `revisionGeometria >= 1` sem alterar o `AssetManager`; malhas dinâmicas ficam fora de `LoteEstatico`, instanciação, LOD, clusters e impostores, e `MeshRenderer::obtenerGpu` reenvia o `MeshGPU` e invalida os limites locais sempre que `revisionGeometria` aumenta.

---

## 6. Terreno CDLOD, 2D, Partículas, Canvas 3D SDF, Destaque, Pós-Processamento e Telemetria

- **Terreno CDLOD (`Rendering/Terreno/`)**:
  - `QuadtreeTerreno` seleciona nós visíveis sobre a grade `(2^n + 1)` com `kCeldasGrilla = 32` e geomorphing de Strugar (`kInicioMorph = 0.66f`), desenhando quadrantes individuais por meio de intervalos de índices sobre uma única malha `33×33`.
  - `TerrenoRenderer` aplica atualizações parciais (`subirRegion`, `subirPinturaRegion`) ao editar com pincéis, usa texturização triplanar com anti-tiling estocástico (`textureGrad`) e libera caches após `120` quadros sem uso.
  - Com instanciamento no backend e sem luzes por nó, os nós consecutivos com a mesma faixa de índices (o nó inteiro ou o mesmo quadrante) vão numa só chamada instanciada, com `uNodo` e `uMorph` de cada cópia nas colunas 0 e 1 dos atributos `7..10`; só se juntam nós consecutivos, então a ordem de rasterização é a da seleção. A passada de profundidade faz o mesmo; sem instanciamento são desenhados um a um.
- **2D (`SpriteRenderer`, `TilemapRenderer`)**: compartilham o shader `"sprite"`, ordenados por `Z` de mundo crescente com alpha blend ativo e `DepthMask = OFF`. `TilemapRenderer` faz baking de uma única malha GPU por `id` de tilemap e só a reconstrói se `revision` mudar. Os sprites consecutivos com a mesma textura, filtro, região e tonalidade (`agruparSpritesContiguos`) são desenhados numa só chamada instanciada (atributos `7..10`, `uInstanciado = 1`) que conserva a ordem de rasterização; sem instanciamento, um a um.
- **Partículas (`ParticulasRenderer`)**: um `GpuParticulasBatch` por `const PerfilParticula*`; passagem 0 com mesclagem alfa ordenada de trás para frente por Z no espaço de visão, e passagem 1 com mesclagem aditiva (`BlendMode::Additive`) sobre billboards alinhados à câmera. Os grupos são montados com os índices de perfil e de caminho próprio que cada partícula guarda nas tabelas de `SistemaParticulas` e desenhados ordenados pelo endereço do perfil e pelo caminho.
- **Canvas 3D SDF (`CanvasRenderer3D`, `AtlasFuente`, `GeometriaCanvas`)**: `AtlasFuente` gera um atlas SDF monocanal (`1024 px` de largura, contorno `128`) com `stb_truetype` a partir de `NotoSans-Regular.ttf`; `GeometriaCanvas` funde trechos contíguos (`Color`, `Imagen`, `Texto`) em quads sobre `PlanoCanvas` desenhados com `"ui3d"` (`fwidth` smoothstep em `0.5`).
- **Destaque de seleção (`ResaltadoSeleccion` + `SceneRendererResaltado.cpp`)**: 3 passagens em alvos auxiliares (`resaltado_silueta`/`resaltado_silueta2d` → `resaltado_distancia` horizontal → `resaltado_borde` vertical com halo externo visível e contorno diagonal pontilhado quando o objeto está ocluído).
- **Pós-processamento (`PasadaEfectos` + `EfectosPantalla` + `ResolucionEfectos` + `ReflexionUniforms`)**:
  - Resolve componentes `EfectoPantalla` (por volume `Zona` com `distanciaMezcla` ou por `Camara`, deduplicando por prioridade/intensidade) e concatena os efeitos dinâmicos de scripts (`EfectosPantalla::global()`).
  - Verifica alterações de arquivos `.frag`/`.glsl` a cada `500 ms` e reflete automaticamente os `uniform` personalizados (`float`, `vec2`, `vec3`, `vec4`, `ColorRGBA`, `sampler2D`).
  - Executa a cadeia em ping-pong sobre `intermedia_[0/1]` até o destino final.
- **Pré-visualização de materiais (`PreviewMaterial`)**: até `16` render targets de `128×128` com `MeshRenderer` próprio e esfera `Primitivas3D::esferaUV(24, 32, 1.0f)`.
- **Telemetria (`EstadisticasCuadro`)**: janela móvel de `60` quadros em `Rendering::Estadisticas::global()` separando passagens de cena (`abrirPasadaEscena`) de pré-visualizações/oficinas (`llamadasDibujoOtros`), incluindo `lotesEstaticos`, `objetosEnLoteEstatico`, `impostoresDibujados`, `impostoresHorneados`, `instancias`, `clusteres`, `descartados[4]`, `mapasSombra`, `mapasSombraReutilizados`, `mapasSombraEstaticosReutilizados`, `msDibujo`, `msFisica` e `msCuadro`.
