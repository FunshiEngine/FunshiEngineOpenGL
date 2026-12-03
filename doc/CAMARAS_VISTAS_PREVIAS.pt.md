# Câmeras e pré-visualizações ao vivo (Fase 2)

[Español](CAMARAS_VISTAS_PREVIAS.md) · [English](CAMARAS_VISTAS_PREVIAS.en.md) · **Português** · [Русский](CAMARAS_VISTAS_PREVIAS.ru.md) · [Deutsch](CAMARAS_VISTAS_PREVIAS.de.md) · [日本語](CAMARAS_VISTAS_PREVIAS.ja.md)

Documentação da Fase 2: a câmera deixou de ser um objeto global (`Camera`) para
ser um **componente** (`CameraComponent`) associado a um `GameObject`, com
**pré-visualizações ao vivo**: cada câmera que tiver ativa a caixa
*Pré-visualização* renderiza a cena numa textura (FBO) e a mostra em sua própria
janela ImGui ("Pré-visualização: \<nome\>").

Inclui o fluxo de edição (janela "Câmeras"), a solução dos crashes encontrados
e o diagnóstico do bug da janela de pré-visualização preta.

---

## 1. Resumo do que foi construído

| Peça | O que resolve |
|---|---|
| `CameraComponent` | Câmera como componente anexável a qualquer `GameObject`; a vista é derivada do `Transform` global do dono. Navegação FPS própria, matrizes de vista/projeção, flag `pintar` para a pré-visualização ao vivo. |
| `RenderTarget` | Render-to-texture com FBO (framebuffer + textura de cor + renderbuffer de profundidade), sem GLAD/glew: as funções são carregadas por ponteiro com `glfwGetProcAddress`. |
| Janela "Câmeras" | Criar câmeras a partir da vista ativa, escolher qual é usada para navegar, ligar/desligar sua pré-visualização e excluí-las. |
| Pré-visualizações | Janela ImGui passiva por câmera que mostra ao vivo o que essa câmera vê. |
| Correções de crash | Corrupção da serialização com `CameraComponent` e stack-buffer-overflow no marcador de frustum (≥2 câmeras). |
| Correção de render | Janela de pré-visualização preta pelo estado do buffer de destino do FBO (`glDrawBuffer`). |

---

## 2. `CameraComponent` — a câmera como componente

Arquivo: `src/Objetos/Componentes/CameraComponent.h` (+ `.cpp`).

Mesmo padrão que `Light`: é anexada a um `GameObject`, normalmente um objeto
vazio com `Transform`. A posição/orientação da vista é derivada do `Transform`
**global** do dono, de modo que o gizmo e o inspetor podem editar a câmera como
qualquer outro objeto.

Estado interno:

- `m_pos[3]`, `m_dir[3]`, `m_left[3]`, `m_up[3]` — base da vista.
- `yawX` / `yawY` — acumuladores de rotação do mouse (navegação FPS).
- `speed` (5.0), `fov` (45°), `nearPlane` (0.1), `farPlane` (1000).
  - Nota: a passada principal usava antes `gluPerspective(far=500)`; agora se
    usa sempre `farPlane = 1000`.
- `pintar` (bool, padrão `false`) — flag da pré-visualização ao vivo. É
  serializada junto com o resto do componente.

API relevante:

- `setUp(GameObject*)` — vincula a câmera ao seu dono.
- `getViewMatrix(float*)` / `getProjectionMatrix(float*, float aspect)` — vistas
  sem cache; a vista é recalculada a partir do `Transform` atual (gizmo,
  picking e render compartilham a mesma fonte de verdade).
- `forward/back/left/right/up/down/diagonales(float dt)` e `updateYaw(dx, dy)` —
  navegação FPS (mesma API da antiga `Camera`).
- `getPintar()/setPintar(bool)` — controle da pré-visualização.

---

## 3. `RenderTarget` — render para textura (FBO)

Novo arquivo: `src/Rendering/RenderTarget.h` (+ `.cpp`).

Objetivo: pintar a cena a partir de qualquer câmera numa textura, sem depender
de GLAD/glew. Os FBO são uma extensão que o `gl.h` do sistema não declara em
todas as plataformas; são carregados por ponteiro com o mesmo mecanismo que o
GLFW usa:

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

Ciclo de vida / operações:

- `resize(w, h)` — cria o FBO + textura RGBA8 (filtro `GL_LINEAR`,
  `GL_CLAMP_TO_EDGE`) + renderbuffer de profundidade `GL_DEPTH_COMPONENT24`,
  anexa a cor em `GL_COLOR_ATTACHMENT0` e a profundidade, e verifica
  `glCheckFramebufferStatus`. Não faz nada se o tamanho não muda (assim a
  textura é reutilizada entre frames).
- `bind()` — `glBindFramebuffer(GL_FRAMEBUFFER, fbo)` **e além disso força o
  buffer de destino/leitura do FBO** (ver §6.3, é a correção da janela preta):

```cpp
void RenderTarget::bind() {
    if (!fbo || !pfnBindFramebuffer) return;
    pfnBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glDrawBuffer(GL_COLOR_ATTACHMENT0);
    glReadBuffer(GL_COLOR_ATTACHMENT0);
}
```

- `unbind()` — volta ao framebuffer 0 (a janela).
- Os FBO são **reutilizados por objeto entre frames**: não são recriados a menos
  que o tamanho mude. Evita rotatividade de texturas na GPU.
- Se `funcionesCargadas()` falhar (GPU sem FBO), imprime `[RenderTarget] FBO no
  disponible en este GPU.` e as pré-visualizações simplesmente não são
  desenhadas.

---

## 4. Pipeline de pré-visualizações no `GameScene`

### 4.1 `dibujarViewportsPrevios()` — passada para o FBO

Roda **antes** da passada principal, em todos os frames:

1. Percorre os `GameObject` com `CameraComponent` e `getPintar() == true`.
2. `camara->setUp(objeto)` (vincula ao dono).
3. Pega ou cria o `RenderTarget` reutilizado para esse objeto.
4. `resize(400, 250)` → `bind()` → `glViewport(0,0,400,250)` →
   `glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT)` (análogo à correção do
   buffer limpo; evita lixo no primeiro frame).
5. Calcula view/projection dessa câmera com `aspect = 400/250`.
6. `dibujarEscena(view, projection, objeto)` — o parâmetro extra é o **"olho"**:
   a câmera que está vendo. O marcador de frustum dessa câmera não é desenhado
   (ela não desenha a si mesma).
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

Constantes: `kPreviewW = 400`, `kPreviewH = 250` (`GameScene.h`).

### 4.2 Refatoração do desenho com "olho"

`dibujarEscena(view, projection, camaraOjo)` → `dibujarGameObjectsConOjo(...)`
→ `dibujarObjectConOjo(...)`. Antes se desenhava direto a partir da `Camera`.
Hoje o render compartilha as matrizes da câmera ativa e os marcadores de
frustum só são pintados para as câmeras que **não** são o olho.

Passada principal (`gameScene()`):

```cpp
dibujarViewportsPrevios();
RenderTarget::unbind();          // volver al framebuffer de la ventana
glViewport(0, 0, fbW, fbH);
// view/projection de getActiveCamera()
dibujarEscena(view, projection, activeCameraObject);
```

### 4.3 `pintarViewportsGUI()` — mostrar as texturas

Dentro de `GUI()` (só quando o editor está ativo, ver §7):

- Para cada pré-visualização desenha
  `ImGui::Begin("Pré-visualização: <inputName>")`.
- Um `ImGui::Image` de 400×250 com **UVs verticais invertidas**
  `(0,1) → (1,0)`: a textura do FBO tem a origem embaixo à esquerda.
- O cast do id da textura para `ImTextureID` usa `(intptr_t)` para não truncar
  em ponteiros de 64 bits.
- Tamanho inicial fixo com `ImGui::SetNextWindowSize(..., ImGuiCond_Once)`
  (janelas flutuantes/recolhíveis, com a extensão de docking nativa do ImGui).

---

## 5. Janela "Câmeras" — fluxo de edição

Dentro de `GUI()`: `pintarVentanaCamaras()` (uma única janela
`ventanaCamarasAbierta`, aberta por padrão).

### 5.1 `agregarCamaraEnVistaActiva()` — criar câmera

1. Garante uma câmera ativa (`getActiveCamera()`); pega seu `Transform`
   global.
2. Cria um `GameObject` vazio (`Modelos3D(nullptr)`) via
   `editorController->createGameObject`.
3. Copia **translação e rotação** do `Transform` global da câmera ativa (a nova
   câmera nasce apontando para o mesmo lugar).
4. Nome único do tipo `"Camara N"` (`N` vem de `contadorCamaras`, com
   verificação de colisão) — necessário porque o ImGui identifica janelas pelo
   título e as pré-visualizações usam o nome do objeto.
5. `pintar = true` (sua pré-visualização aparece sozinha),
   `setActiveCamera(creada)` e `selectObject(creada)` para poder posicioná-la
   com o gizmo.

### 5.2 Elementos da janela

- Botão **“Adicionar câmera”** → cria a câmera na vista ativa (ver acima).
- Lista de objetos com câmera; cada linha tem:
  - `Selectable "Usar"` → `setActiveCamera(objeto)` (a navegação e a vista
    principal passam para essa câmera). Tooltip: *"Usar esta câmera (navegação
    + vista)"*.
  - `Checkbox "Pré-visualização"` → `camara->setPintar(...)` (liga/desliga sua
    janela de pré-visualização).
  - `SmallButton "Excluir"` → apaga a câmera. Se era a `requestedActiveCamera`,
    ela é limpa (para que `getActiveCamera` recalcule). Depois de mudar a lista
    há um `break` (não continuar iterando sobre nós que já não existem).

### 5.3 Resolução da câmera ativa

`getActiveCamera()` (sem recursão infinita; o caso de semeadura só ocorre uma
vez):

1. Se `requestedActiveCamera` continua viva no `sceneRegistry` e mantém seu
   `CameraComponent` → essa é a ativa. Se já não existe, é redefinida para
   `nullptr`.
2. Senão, a **primeira** câmera da cena (varredura linear).
3. Se a cena não tem nenhuma → semeia um objeto vazio `"CamaraPrincipal"` com
   `Transform` (posição `(0, 8, 40)`, olhando para `-Z` rumo à origem onde fica
   a grade; a posição histórica `(1, 1, -50)` ficava de costas para ela) +
   `CameraComponent`, e tenta de novo.

`setActiveCamera(object)` valida que o objeto exista no `sceneRegistry` e que
tenha `CameraComponent`; só então o atribui a `requestedActiveCamera`.

---

## 6. Bugs encontrados e corrigidos durante a Fase 2

### 6.1 Corrupção ao salvar/carregar com câmeras (serialização)

**Sintoma:** o app fechava ao adicionar câmeras e salvar/recarregar a cena.

**Causa:** a cena é salva automaticamente ao sair e carregada automaticamente
ao iniciar (`main.cpp`). `ComponentFactory` só reconhecia o tipo `"Camera"`,
mas o nome RTTI que a serialização deixa é `"CameraComponent"` (resultado de
`demangle(typeid(...).name())`). Ao não reconhecer o nome, `loadComponent`
pulava o componente e o stream binário ficava **dessincronizado** → dados
corrompidos e crash ao carregar cenas que continham câmeras.

**Correção** em `src/Objetos/Componentes/ComponentFactory.cpp`:

```cpp
if (typeName == "CameraComponent" || typeName == "Camera")
    return std::make_unique<CameraComponent>();
```

`"Camera"` é mantido como alias para compatibilidade.

### 6.2 Stack-buffer-overflow no marcador de frustum

**Sintoma:** crash (stack-buffer-overflow) com ≥2 câmeras na cena.

**Causa:** `dibujarMarcadorCamara` desenha o octaedro do frustum de cada câmera
com uma tabela `edges[12][2]` cujos índices vão de 0 a 7, mas os vértices
estavam em dois arrays separados `vN[4][3]` / `vF[4][3]` de 4 elementos cada.
Acessar `vN[7]` é uma leitura fora da pilha. Foi reproduzido com gdb + ASan
(build com sanitizers, ver §8).

**Correção:** um só array de 8 vértices:

```cpp
float vFrustum[8][3];   // se llena con los 4 del near + 4 del far
// edges[12][2] indexa 0..7 sobre vFrustum
```

### 6.3 Janela de pré-visualização preta / "não faz nada"

**Sintoma (relato do usuário):** *"a janela de pré-visualização não faz nada, a
ideia é que a câmera esteja nessa janela"*: a janela aparecia, mas
vazia/inerte.

**Diagnóstico (como foi encontrado):** foi instrumentada temporariamente uma
sonda de pixels dentro da passada de pré-visualização (ler o FBO com
`glReadPixels` e contar pixels não pretos). Resultado revelador:

| Cenário | Pixels não pretos (de 100 000) |
|---|---|
| `dibujarEscena` sobre o FBO, sem `glDrawBuffer` explícito | **0** (textura vazia) |
| Com um `glClear` de controle (azul) antes de desenhar | 23 180 (o FBO **desenha** sim) |
| Com `glDrawBuffer(GL_COLOR_ATTACHMENT0)` + `glClear` | **92 330** |

O FBO escrevia bem; o problema era o **estado do buffer de destino**: em
contextos GL legados o `DRAW_BUFFER` do FBO pode ficar em `GL_BACK`, de modo
que todos os draws são descartados e a textura permanece preta — exatamente a
janela "que não faz nada".

**Correção** (dupla):

1. `RenderTarget::bind()` força o destino correto do FBO:
   ```cpp
   glDrawBuffer(GL_COLOR_ATTACHMENT0);
   glReadBuffer(GL_COLOR_ATTACHMENT0);
   ```
2. A passada de pré-visualização faz um `glClear(COLOR | DEPTH)` explícito
   depois de `bind()` + `glViewport` (primeiro frame sem lixo).

**Achado menor (não corrigido agora):** `mallaScene` emite `glEndList()` sem
um `glNewList` anterior → gera um `glGetError() == 0x0502`
(GL_INVALID_OPERATION) benigno tolerado pelo pipeline fixo. Também resta um
aviso do UBSan **benigno** em `ImGuizmo.cpp:1029-1031` (valor `4294967295` lido
como `OPERATION`); não aborta a execução.

---

## 7. Como funciona o frame (resumo)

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

- As **pré-visualizações** são renderizadas em todos os frames (passada barata
  de 400×250); as **janelas** só são desenhadas quando o editor está ativo.
- A passada principal sempre volta ao framebuffer 0 com o viewport completo,
  para que mexer nos FBO não suje a janela principal.

---

## 8. Verificação e reprodução

**Build (Debug com sanitizers, detalhe importante):** o CMake habilita
AddressSanitizer + UBSan por padrão — foi assim que o overflow de §6.2 foi
pego.

```bash
cmake --build build --target FunshiEngineGL -j4
```

> Nota histórica: para reproduzir esses bugs foi usada temporariamente uma
> instrumentação de diagnóstico (um hot-wire de câmera ao iniciar e uma sonda
> de pixels controlada por variáveis de ambiente). Os dois branches foram
> revertidos e o código final não os contém; as correções foram verificadas
> com os sanitizers do build Debug.

---

## 9. Arquivos criados / modificados

| Arquivo | Mudança |
|---|---|
| `src/Rendering/RenderTarget.h` / `.cpp` | **Novos.** FBO render-to-texture com ponteiros `glfwGetProcAddress`. |
| `FunshiEngineGL/FunshiEngineGL.vcxproj` / `.filters` | **Removido.** Carregava caminhos absolutos de outra máquina (`glad.c` numa pasta de downloads) e o CMake já gera os projetos do Visual Studio: o `.sln` do build basta. |
| `src/Objetos/Componentes/CameraComponent.h` / `.cpp` | Câmera como componente + flag `pintar`. |
| `src/GUI/ObjetosGUI/Camera/SettingsCamera.h` / `.cpp` (e registro na GUI) | Inspeciona `CameraComponent`, expõe FOV / planos / speed e a caixa de pré-visualização. |
| `src/Objetos/Componentes/ComponentFactory.cpp` | Aceita `"CameraComponent"` (correção §6.1). |
| `src/Scenes/GameScene.h` / `.cpp` | `dibujarEscena`/`dibujar*ConOjo` com olho; `dibujarViewportsPrevios`; `pintarViewportsGUI`; `pintarVentanaCamaras`; `getActiveCamera`/`setActiveCamera`/`agregarCamaraEnVistaActiva`; marcador com `vFrustum[8][3]` (correção §6.2); passada de pré-visualização com `glClear` (correção §6.3). `GUI()` restaurado no header. |
| `src/Rendering/RenderTarget.cpp` | `glDrawBuffer`/`glReadBuffer` em `bind()` (correção §6.3). |

---

## 10. Uso (fluxo do editor)

1. Abrir o editor e pressionar `E` (menu/editor ativo → aparecem a janela
   "Câmeras" e as pré-visualizações).
2. Posicionar a vista atual (WASD + mouse FPS).
3. Em "Câmeras" → **Adicionar câmera**: é criado um objeto vazio com câmera
   nessa posição/orientação, ele fica selecionado (é movido com o gizmo,
   `1`/`T` para translação, `2`/`R` para rotação, `3`/`U` para escala), sua
   pré-visualização "Pré-visualização: Camara N" aparece ativa e ele passa a ser
   a câmera ativa.
4. **Usar** em outra câmera → a navegação e a vista principal mudam para ela.
5. **Pré-visualização** (caixa) → liga/desliga cada janela de
   pré-visualização.
6. **Excluir** → apaga a câmera (e sua janela).
7. Ao fechar, a cena é salva automaticamente; ao abrir, é carregada
   automaticamente (sem corrupção).

---

## 11. Pendências / possíveis próximos passos

- [ ] Conectar a janela de pré-visualização com a **seleção**: clicar dentro de
      uma pré-visualização para escolher essa câmera (hoje é passiva).
- [ ] Mostrar as janelas de pré-visualização durante o gameplay como "camera
      monitor": a passada FBO já roda em todos os frames, mas as janelas só são
      desenhadas com o editor ativo.
- [ ] Limpar o `glEndList()` órfão de `mallaScene`.
- [ ] Versionamento/validação da serialização binária (evitaria o tipo de
      dessincronização de §6.1 em futuras mudanças de componentes).

> Resolvido depois desta fase: o aviso do UBSan de `ImGuizmo` (operação
> inválida 4294967295) foi corrigido inicializando `mOperation` no começo de
> `Manipulate`; a física já não simula fora do modo Play; e o gizmo já não gera
> duplicações visuais com o wireframe do collider.
