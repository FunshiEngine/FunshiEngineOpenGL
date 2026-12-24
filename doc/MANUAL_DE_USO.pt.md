<!--
    FunshiEngineGL - Motor de juegos 3D con OpenGL e ImGui
    Copyright 2026 Gianfranco Ivan Enrique

    SPDX-License-Identifier: Apache-2.0
-->

# Manual de uso do FunshiEngineGL

[Español](MANUAL_DE_USO.md) · [English](MANUAL_DE_USO.en.md) · **Português** · [Русский](MANUAL_DE_USO.ru.md) · [Deutsch](MANUAL_DE_USO.de.md) · [日本語](MANUAL_DE_USO.ja.md)

Guia prático para usuários do editor: como montar uma cena, atribuir assets
arrastando-os e escrever scripts com a API exata que o motor expõe.

> Documentação complementar: [README.pt.md](../README.pt.md) (recursos e
> compilação), [PROJECT_STRUCTURE.pt.md](PROJECT_STRUCTURE.pt.md) (arquitetura),
> [CAMARAS_VISTAS_PREVIAS.pt.md](CAMARAS_VISTAS_PREVIAS.pt.md) (câmeras) e
> [DOCUMENTACION.pt.md](DOCUMENTACION.pt.md) (notas internas de
> arquitetura).

## Conteúdo

1. [Requisitos e início rápido](#1-requisitos-e-início-rápido)
2. [Projetos e estrutura de pastas](#2-projetos-e-estrutura-de-pastas)
3. [Tour pelo editor](#3-tour-pelo-editor)
4. [Objetos e componentes](#4-objetos-e-componentes)
5. [Desfazer / refazer operações do editor](#5-desfazer--refazer-operações-do-editor)
6. [Assets por arrastar e soltar](#6-assets-por-arrastar-e-soltar)
7. [Física](#7-física)
8. [Áudio](#8-áudio)
9. [Interfaces de jogo (HUD)](#9-interfaces-de-jogo-hud)
10. [Câmeras](#10-câmeras)
11. [Salvar e abrir cenas](#11-salvar-e-abrir-cenas)
12. [Aparência e configurações do editor](#12-aparência-e-configurações-do-editor)
13. [Scripts: conceitos e ciclo de vida](#13-scripts-conceitos-e-ciclo-de-vida)
14. [Scripts em C++: referência completa](#14-scripts-em-c-referência-completa)
15. [Scripts em Java (JNI)](#15-scripts-em-java-jni)
16. [Hot reload e depuração](#16-hot-reload-e-depuração)

17. [Terminal integrado](#17-terminal-integrado)
18. [Mods do editor (.fmod)](#18-mods-do-editor-fmod)
19. [API de inspeção da cena](#19-api-de-inspeção-da-cena)
20. [Partículas e efeitos](#20-partículas-e-efeitos)
21. [Interface de jogo nativa (Canvas)](#21-interface-de-jogo-nativa-canvas)
22. [Efeitos de tela](#22-efeitos-de-tela)

---

## 1. Requisitos e início rápido

**Dependências:** CMake >= 3.16, compilador com C++17, OpenGL 3.3 core (sem GLU),
GLFW, GLM, Assimp e Bullet. Java é opcional (só para scripts Java): se o build
encontrar um JDK, o suporte `FUNSHI_JAVA=ON` é compilado automaticamente.

O **perfil core é obrigatório**: o motor pede um contexto OpenGL 3.3 core
(GLFW `GLFW_OPENGL_CORE_PROFILE` + `GLFW_OPENGL_FORWARD_COMPAT`) porque toda a
sua renderização usa shaders e nenhum estado fixo. Se a GPU não o suportar, a
inicialização para com uma mensagem no console e a janela não abre; nesse caso
é preciso atualizar o driver. O requisito real é GLSL 330, que é o que os
shaders do motor exigem.

```bash
cmake -S FunshiEngineGL -B FunshiEngineGL/build
cmake --build FunshiEngineGL/build -j$(nproc)
./FunshiEngineGL/build/FunshiEngineGL
```

**Primeiros passos:**

1. O menu inicial mostra a caixa **Projeto atual** com o projeto escolhido
   (nome, tipo 2D ou 3D e data da última modificação) e o botão **Iniciar
   estúdio**. Em **Opções** escolhem-se o idioma, o áudio, a aparência, os
   controles e os atalhos. Abra **Configurar projeto**: a caixa da esquerda
   tem **Criar projeto**, **Projetos** e **Importar projeto**. Para criar um,
   escolha o cartão 2D ou 3D e digite o nome na caixa **Dados do projeto**; o
   botão **Criar projeto** o cria com suas pastas. Em **Projetos** escolha um
   com um clique (clique duplo entra direto no editor). Com o botão direito
   sobre um projeto abre-se **Editar nome**: digite o novo nome e o modal o
   confirma, renomeando a pasta na hora. O mesmo menu de contexto oferece
   **Excluir projeto**: o modal pede confirmação e apaga do disco a cena, os
   assets e as configurações desse projeto (irreversível). Se você excluir o
   projeto aberto, o motor volta ao estado "sem projeto".
2. Navegue pela cena com `W`/`A`/`S`/`D`, `Espaço`/`Shift` e o mouse (navegação FPS).
   `E` oculta os painéis; `Escape` volta ao menu durante a edição. Em Depuração ou
   Jogo, o `Escape` é do jogo (por exemplo, para abrir a pausa dele) e não
   encerra a simulação: encerre-a com o botão do painel de simulação, no topo,
   ou com `F7`. O `E` não oculta esse painel. Se o jogo capturou o cursor,
   `Ctrl` + clique direito o libera para alcançar os botões; um clique sobre o
   jogo o devolve.

---

## 2. Projetos e estrutura de pastas

Ao criar um projeto, o motor gera a estrutura em
`{app}/FunshiEngine-DATA/Proyects/<projeto>/`:

> **Onde ficam os dados.** `{app}` é a pasta do executável quando o motor
> está em uma pasta onde pode escrever: o build de desenvolvimento e também a
> instalação do Windows, que é por usuário
> (`%LOCALAPPDATA%\Programs\FunshiEngineGL`, sem pedir permissões de
> administrador). Se o motor estiver em uma pasta onde não pode escrever —uma
> cópia em `Program Files`, uma pasta montada somente leitura, o motor
> executado como administrador—, ele usa
> `%APPDATA%\FunshiEngineGL\FunshiEngine-DATA` (Windows) ou
> `$XDG_DATA_HOME/FunshiEngineGL/FunshiEngine-DATA`, com alternativa em
> `~/.local/share/FunshiEngineGL/FunshiEngine-DATA` (Linux e macOS). O caminho
> efetivo é impresso no console ao iniciar e a migração da pasta anterior, se
> havia algo, é avisada na barra de estado. Os projetos migrados continuam
> funcionando: os caminhos dos assets são salvos relativos ao projeto, não
> absolutos.
>
> **A CLI usa a mesma pasta.** Ao iniciar, o editor anota a sua pasta de dados
> em `ubicacion-motor.json`, dentro da pasta de dados por usuário
> (`%APPDATA%\FunshiEngineGL` no Windows, `~/.local/share/FunshiEngineGL` no
> Linux). A FunshiCLI a usa se não tiver outra configurada (`projectsDataDir`
> ou `FUNSHI_DATA_DIR`), assim os projetos criados com a CLI aparecem no
> editor. Um jogo exportado não a anota.
>
> O log de inicialização (`logs/FunshiEngineGL_<AAAAMMDD_HHMMSS>.log`, veja a árvore)
> também fica nessa pasta de dados, de modo que é gravado mesmo que o motor
> esteja em uma pasta onde não se pode escrever. Se essa pasta também não
> aceitar escrita, o motor recorre à pasta temporária do sistema
> (`%TEMP%\FunshiEngineGL\logs` ou `/tmp/FunshiEngineGL/logs`), e só se as três
> opções falharem ele fica sem arquivo de log e escreve no console.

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
│       │   ├── Rendimiento.json          ← interruptores de desempenho (opcional)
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

**Arquivo de projeto (`.fnep`).** Cada projeto tem um `<projeto>.fnep`
dentro da sua pasta. Abri-lo (clique duplo, ou `FunshiEngineGL caminho/do/projeto.fnep`)
inicia o editor direto nesse projeto, sem passar pelo menu. O editor o
cria ao criar o projeto, o renomeia junto com o projeto e, ao iniciar, o
gera para os projetos que ainda não o têm. É um JSON pequeno
(`formato`, `version`, `nombre`, `motor`); um `.fnep` copiado para fora da
pasta do seu projeto não abre (o editor avisa no log e inicia no menu).

**Importar um projeto.** Em **Configurar projeto → Importar projeto** você
traz um projeto que está em outro lugar (por exemplo, copiado de outro
computador ou de um pen drive):

1. Clique em **Escolher pasta...** e escolha a pasta do projeto, ou **Escolher
   arquivo .fnep...** e escolha o `.fnep` dele.
2. O editor verifica se é um projeto (tem `Memory/` e `src<Nome>/`) e
   sugere o nome. Se já existir um projeto com esse nome, digite outro.
3. Clique em **Importar**: o projeto é **copiado** para a pasta de projetos
   (`Proyects/`); o original não é modificado. Com outro nome, `src<Nome>` e
   o `.fnep` são renomeados.
4. O projeto aparece em **Projetos**; abra-o dali como qualquer outro.

Se a cópia falhar (disco cheio, permissões), nada fica pela metade: a cópia é
feita primeiro em uma pasta oculta e só ao terminar recebe o nome final.

Associar a extensão ao editor:

- **Windows**: o instalador faz isso.
- **Linux**: execute `packaging/instalar_asociacion_linux.sh <pasta de instalação>`
  uma vez (instala o lançador e o tipo MIME para o usuário atual).


Na árvore, as pastas marcadas com `#` são criadas pelo motor (não é preciso
criá-las à mão). O motor cria a sua pasta global `Mods/` e, ao criar um
projeto, `Memory/` e `src<projeto>/`: as pastas de assets (`Sonidos/`,
`Scripts/`, os `Mods/` do projeto) são criadas pelo usuário, no explorador
de arquivos, onde forem necessárias. Nenhum asset depende de uma pasta
específica: o motor salva o **caminho** do arquivo, então o arquivo pode
estar em qualquer pasta dentro de `src<projeto>/`. A árvore de arquivos do
editor lista a **raiz do projeto** (`src<nome>`).

> **Nota de empacotamento:** no instalador do Windows o explorador aponta para
> a raiz do projeto; em builds de desenvolvimento antigos (Linux) podia apontar
> para a de scripts. Se um dropdown ou um arrastar e soltar aparecer vazio,
> verifique qual raiz a sua árvore lista.

**Operações com arquivos.** Na **grade** da pasta selecionada (clique direito
sobre um item) o menu de contexto oferece "Renomear", "Excluir arquivo" ou
"Excluir pasta" (conforme o caso); na **árvore**, o mesmo menu aparece sobre a
pasta (além de "Nova pasta"), e a renomeação pede o nome em um **diálogo** com
o campo pronto para digitar: `Enter` confirma e `Escape` (ou **Cancelar**)
descarta. Nos dois painéis o diálogo é o mesmo. Excluir pede confirmação em um
diálogo e **não pode ser desfeito**: ao apagar uma pasta, todo o seu conteúdo
também desaparece, e a árvore e a grade são atualizadas na hora. O
**desfazer/refazer** (`Ctrl+Z` / `Ctrl+Y`) não cobre a exclusão de arquivos.

**Caminhos da cena.** As malhas, texturas, fontes de script e arquivos de
áudio que a cena usa são salvos **relativos** à pasta `src<projeto>/`. Por
isso, ao renomear um projeto (menu inicial) ou mover a pasta inteira dele, as
cenas continuam carregando sem mexer em nada: a raiz `src<nome>` se desloca
inteira com o projeto. Dentro do explorador, ao **renomear** ou **mover** um
arquivo ou pasta, o motor reescreve na hora as referências da cena que
apontavam para esse caminho e salva a cena modificada. Limitações:
uma **cópia** (arrastar com `Ctrl`) não é rastreada, porque nenhum dos dois
caminhos muda; as mudanças feitas **fora** do motor (Explorador do Windows, um
terminal, um `mv`) só servem para atualizar a árvore de arquivos, não
reescrevem nada, então aí sim é preciso arrastar de novo o asset no seu
inspetor.
Se uma referência ficou apontando para um arquivo que não existe mais, ao
**abrir a cena** o motor procura esse arquivo pelo nome dentro da pasta do
projeto: com **uma única correspondência** ele repara a referência, registra no
log (`[escena] ruta reparada: ...`) e salva a cena; com **várias** ou
**nenhuma** ele não adivinha e deixa o caminho como estava, e aí sim é preciso
arrastar de novo o asset no seu inspetor (o inspetor de script também avisa
`El fuente del script no existe` com o caminho procurado).

**Manifesto de assets (`SceneAssets.json`).** Junto aos binários da cena o
motor mantém `Memory/Binarios/SceneAssets.json`, um complemento legível que
centraliza os caminhos de asset de cada objeto (malha, as 4 texturas do
material e a dll de script). Ele não substitui o `.db`: é regenerado a **cada**
salvamento e, ao carregar, seus caminhos têm **precedência** sobre os do `.db`
(as cenas antigas, sem manifesto, carregam do mesmo jeito a partir do `.db`).
Ao renomear/mover assets, o salvamento automático o mantém atualizado.

**Salvar sem sair (Ctrl+S).** O editor salva o projeto completo
(cena + manifesto + configuração de janelas/gizmo/câmera) com `Ctrl+S`, além do
salvamento automático ao sair. O atalho funciona **sempre**, inclusive enquanto
você digita em um campo de texto: salvar não tira nenhuma tecla do campo e
assim evita perder a alteração recém-digitada (renomear um objeto e salvar sem
clicar em outro lugar). `Ctrl+Z` e `Ctrl+Y` são deixados ao campo, que ali tem o
seu próprio desfazer/refazer. Se não houver projeto aberto, a barra de estado
avisa em vez de ignorar o atalho.

---

## 3. Tour pelo editor

No topo fica a **barra de menu** (Arquivo, Editar, Objeto, Janelas, Gizmo, Android e
Ajuda). **Editar** tem Desfazer, Refazer e Excluir selecionado; **Objeto** cria um
objeto simples ou uma câmera; **Ajuda** mostra os atalhos de teclado vigentes e a
versão do motor. Logo abaixo, a **barra de ferramentas** escolhe a ferramenta do gizmo
(Mover, Rotacionar, Escalar) e seus eixos (Local ou Global), tem no centro os botões da simulação (Jogo e Depuração; durante a execução,
Pausar, Reset e Encerrar). O nome do projeto e seu tipo (2D ou 3D) aparecem
à direita da barra de menu. Bem embaixo, a **barra de estado** mostra a
última mensagem do registro e a quantidade de erros e avisos, além dos quadros por segundo; um clique abre a aba
**Registro** do Console.

Os painéis padrão são **Hierarquia** e **Projeto** à esquerda, **Vista
da cena** no centro, **Inspetor** à direita e **Conteúdo** e **Console**
embaixo.

Acima da imagem, a **barra da vista da cena** tem três grupos. **Escritorio |
Telefono** escolhe se a cena aparece como no computador ou dentro do simulador
de telefone. **Sombreado | Malha** desenha os objetos com seus materiais e luzes
ou só com as arestas dos triângulos. **Grade** e **Gizmos** ligam ou desligam
cada ajuda separadamente: Grade oculta o chão do editor e Gizmos oculta as setas
de mover, a guia de eixo e os marcadores de luzes, câmeras e colisores (o clique
num objeto continua selecionando-o). Malha só muda a vista da cena (as
pré-visualizações de câmera e o jogo continuam sombreados) e não aparece em
OpenGL ES (Android), que não consegue desenhar arestas.

**Estatísticas**, no mesmo grupo, mostra no canto superior esquerdo da vista quanto cada quadro demora, quanto é desenhado (chamadas de desenho, triângulos, objetos, passadas de sombra) e quanto a física demora, em média dos últimos 60 quadros. O que as pré-visualizações do editor desenham é contado à parte. Os mesmos números são obtidos com o comando `stats` do canal de controle.

**Desempenho do projeto** (menu Projeto) reúne os interruptores de desempenho do jogo: um perfil (baixo, médio, alto ou personalizado) e caixas de desenho (descartar o que fica fora da câmera ou longe, tamanho mínimo na tela, faces de trás, instanciamento, lote estático, oclusão), qualidade (níveis de detalhe, partículas ao longe, animações fora da câmera), sombras (distância, reutilizar as sombras que não mudaram, resolução máxima) e física (passos por segundo, subpassos, suavização, pôr para dormir corpos parados). **Salvar** escreve `Memory/Rendimiento.json`, que a exportação copia junto ao jogo. Sem esse arquivo valem os valores padrão: todas as otimizações ligadas, menos a oclusão. As opções que o motor ainda não aplica dizem «ainda sem efeito».

**Recortar malhas grandes em pedaços** vem ligada. A **oclusão** (desligada por padrão) não desenha os objetos que ficam atrás de outros: usa a profundidade de um quadro anterior, reduzida a uma imagem pequena, e precisa de **Ordenar objetos** ou da instanciação. Se a câmera girar ou se mover rápido, não descarta nada até o quadro seguinte; um objeto que aparece de repente pode demorar um quadro. O que é descartado aparece nas estatísticas como `occlusion`.

**Recortar malhas grandes em pedaços** divide cada malha com mais de 8192 triângulos (sem ossos) em pedaços de até 124 triângulos e desenha só os visíveis: os que ficam fora da câmera, de costas (com as faces traseiras descartadas) ou ocultos (com a oclusão) não são enviados. Não vale para cópias desenhadas com instanciação nem para os níveis de detalhe simplificados. As estatísticas contam isso em `clusters`.

**Faces de trás**: com a caixa marcada, as faces de trás dos modelos não são desenhadas (quase metade dos triângulos). Vem marcada por padrão. Um material com **Dupla face** (caixa do Material) desenha as duas faces mesmo assim: serve para folhas, tecidos ou planos vistos dos dois lados. Se um modelo tiver as faces invertidas (seria visto por dentro), o console avisa ao carregá-lo. **Ordenar os objetos ao desenhar** desenha primeiro o que está perto, agrupado por material, e deixa os objetos transparentes para o fim, de trás para a frente: os transparentes ficam corretos através de outros e cada pixel é pintado menos vezes. Também vem marcada por padrão. **Instanciamento** (marcado por padrão) desenha numa só chamada todas as cópias visíveis do mesmo modelo com materiais de valores iguais: mil caixas iguais custam quase o mesmo que uma. Não se usa com modelos animados por ossos, objetos transparentes nem com o objeto selecionado. **Reutilizar as sombras que não mudaram** (marcado por padrão) não redesenha o mapa de sombra de uma luz se nem a luz nem nada que projete sombra dentro do seu alcance mudou desde o quadro anterior: fica igual e a cena parada quase não gasta com sombras. Um modelo animado por ossos dentro do alcance faz essa luz ser desenhada sempre. **Gerar níveis de detalhe automáticos** (ligado por padrão, dentro de Níveis de detalhe) simplifica ao carregar as malhas com mais de 512 triângulos: um objeto que aparece pequeno na tela desenha a metade, um quarto ou um oitavo dos triângulos. Um **viés** mais alto baixa o detalhe antes. O objeto selecionado é sempre desenhado completo.

| Tecla / ação | Função |
|---|---|
| `W` `A` `S` `D` | Mover a câmera livre do editor (diagonais normalizadas). Só em Edição ou Depuração, com as interfaces ocultas (`E`) ou o botão direito pressionado sobre o viewport |
| `Espaço` / `Shift esq.` | Subir / descer a câmera (mesma condição de `WASD`) |
| Mouse / clique dir. | O mouse só move a câmera com o cursor oculto (`C`) ou enquanto o botão direito está pressionado; o clique direito navega **sem** ocultar as interfaces e, com o cursor visível, não ativa a órbita (sensibilidade em Opções) |
| `E` | Mostrar/ocultar só os painéis da GUI; ao ocultá-los o cursor fica visível e não gira a câmera; não altera gizmos, guias nem marcadores visuais |
| `C` | Com a GUI oculta, alterna ocultar/mostrar o cursor. Com o cursor oculto o mouse pode olhar livremente e o clique direito ativa a órbita |
| `F5` | Iniciar Depuração: simula física, scripts e áudio, e permite editar a cena |
| `F6` | Pausar/retomar a simulação ativa sem reiniciá-la (Depuração ou Jogo) |
| `F7` | Encerrar a simulação e restaurar a cena ao estado anterior ao início |
| `Ctrl+S` | Salvar o projeto a quente (cena + manifesto + config) |
| `Ctrl+Z` | Desfazer a última ação do editor |
| `Ctrl+Y` | Refazer a ação desfeita |
| `Ctrl+C` / `Ctrl+X` / `Ctrl+V` | Copiar / recortar / colar o objeto selecionado da hierarquia (veja a seção 4) |
| `Ctrl+D` | Excluir o objeto selecionado sem diálogo de confirmação (recupera-se com `Ctrl+Z`) |
| `Escape` | Durante Depuração ou Jogo: vai para o jogo e não encerra a simulação (encerre com `F7` ou com o painel de simulação). Na edição: voltar ao menu; no menu: não faz nada. Com um menu ou uma janela pop-up aberta, só a fecha |
| `1` / `T` | Gizmo: translação (desliga a guia de eixo) |
| `2` / `R` | Gizmo: rotação (desliga a guia de eixo) |
| `3` / `U` | Gizmo: escala (o `Y` sozinho é usado pela guia de eixo; desliga a guia) |
| `X` / `Y` / `Z` | Guia de eixo do objeto selecionado (veja abaixo) |
| `G` | Gizmo local / mundo (gizmo e guia de eixo) |
| Clique no objeto | Selecionar no viewport |

Fora de uma simulação, a barra da cena oferece **Depuração** e **Jogo**.
Durante qualquer um dos dois modos, esses botões são substituídos por
**Pausar/Retomar**, **Reset** e **Encerrar**. A Depuração mantém o modo
editável de sempre: a física e os scripts avançam, e as alterações feitas
durante a simulação são descartadas ao encerrar e a cena volta ao estado
anterior ao início, igual ao Jogo. Os controles aparecem como ícones e o nome
aparece ao passar o cursor. O Jogo executa a cena sem permitir operações de
edição e oculta a grade, os gizmos, as guias e os marcadores auxiliares; os
objetos e componentes da cena continuam sendo desenhados. **Reset** restaura o
estado completo salvo ao iniciar a simulação, sem sair dela.

Clicar em um objeto da árvore ou do viewport o seleciona; o Inspetor mostra os
seus componentes à direita. Na árvore, a seleção é confirmada ao soltar o
botão: se o ponteiro se desloca pelo menos 6 px enquanto está pressionado, isso
é interpretado como arrastar e o objeto que o Inspetor já mostra é mantido.
Clicar em uma área vazia da janela desfaz a seleção (para colar na raiz ou
soltar a seleção).

**Vários objetos:** `Shift` + clique (na árvore ou na vista) soma objetos à
seleção e `Ctrl` + clique na árvore alterna um. Com mais de um, o Inspetor
mostra quantos são e só os componentes que todos têm (sem nome, ID nem
etiqueta, que são de cada objeto). O que você muda em um componente vale para
todos, só na variável que você mexeu (por exemplo, a escala não move a posição
de cada um), e um `Ctrl+Z` desfaz em todos. **Adicionar componente** adiciona a
todos que o aceitam e **Remover componente** tira de todos. O que não tem
variável própria (pintar um terreno ou um tilemap) muda só no objeto
principal, e o painel avisa.

---

## 4. Objetos e componentes

- **Criar objetos:** "New GameObject" (cria na cena um objeto simples que tem apenas o componente `Transform`).
- **Menu de contexto na hierarquia:** o clique direito sobre um objeto mostra quatro
  opções: **Alterar ID**, **Renomear**, **Desaninhar para a raiz** e **Excluir**.
  "Desaninhar para a raiz" só aparece quando o objeto está pendurado em um pai
  intermediário: um filho direto da raiz já está no nível superior, então não há
  nada para desaninhar. O clique direito em uma área vazia do painel mostra "New GameObject".
- **Componentes:** `Transform`, `Color`, `Model`, `Material`, `Materiales`, `Light`,
  `CameraComponent`, `Grid`, `Skybox`, `SpriteRenderer`, `Animador2D`, `Tilemap`, `Terreno`,
  colisores (esfera / cubo / malha / tilemap / terreno), `RigidBody`, `AudioSource`,
  `InterfaceComponent`, `Canvas`, `RectTransformUI`, `ImagenUI`, `PanelUI`, `TextoUI`, `BotonUI`, `EmisorParticulas`, `Sombras` e `Script`.
- **Materiais por região (`Materiales`):** cada parte da malha (a face de um
  cubo, a parte de um personagem) pode ter o seu próprio material e as suas
  texturas. O painel lista uma entrada por região; "Sincronizar com o modelo"
  adiciona as regiões que o arquivo do modelo declara, com o nome do material
  que ele traz. Se uma região não tiver material próprio, ela é desenhada com o
  material único do objeto.
- **Pré-visualização do material:** o painel de `Material` (e o de cada região
  de `Materiales`) desenha uma **esfera de amostra** com o material que está
  sendo editado, com luz própria. Ela se redesenha sozinha quando o material
  muda (cor, brilho ou textura), então o efeito da mudança é visto sem sair do
  painel. A esfera usa as texturas do slot difuso; os demais slots são
  aplicados como na cena.
- **Inspetor:** no topo ficam o nome do objeto (em toda a largura, com o seu ID
  em cinza) e a sua tag. Cada componente é uma caixa com cabeçalho: seta para
  recolhê-la, ícone, nome em negrito e um menu de três pontos (ou clique direito
  no cabeçalho) com Mover para cima, Mover para baixo e Excluir componente. Os
  componentes que têm interruptor de ativo (Corpo rígido, interfaces de jogo) o
  mostram como caixa de seleção no cabeçalho. Dentro da caixa cada propriedade é
  uma linha: o nome à esquerda (38% da largura) e o valor à direita. Os vetores
  mostram X, Y e Z em uma só linha, cada eixo com uma etiqueta colorida que
  também pode ser arrastada para mudar o valor. O `Transform` mostra Posição,
  Rotação e Escala; a rotação é editada em graus como ângulos de Euler
  (internamente continua salva como ângulo + eixo) e as suas mudanças são
  desfeitas com `Ctrl+Z`. O botão "Adicionar componente" no fim da lista (ou
  clique direito em um lugar vazio) abre o menu de componentes. O ícone vem do
  tipo de componente (não é salvo na cena) e o conjunto completo de imagens está
  em `Imagenes/GUI-Image/Component-Image/`.
- **Caixas do Inspetor:** à esquerda do nome fica um bloco com o ícone do
  objeto; a etiqueta é escolhida numa lista suspensa que também permite digitar
  uma nova. O painel usa uma paleta cinza neutra e o azul fica para caixas de
  seleção, seleção e foco. Em **Modelo**, a linha Malha mostra o arquivo com o
  seu ícone: solte um modelo nela a partir do explorador, ou o botão redondo
  abre a lista de modelos 3D do projeto com busca. Em **Luz**, o Tipo é uma
  lista suspensa, as cores são amostras que abrem o seletor (Difuso também em
  hexadecimal) e a atenuação fica numa seção recolhível. Nos **colisores** o
  Raio é aplicado ao soltar o campo ou com Enter, sem botão Confirmar, e é
  desfeito com `Ctrl+Z`; o mesmo vale para trocar a malha.
- **Hierarquia:** arraste um objeto sobre outro na árvore para mudar o pai; o
  motor rejeita ciclos e a raiz. "Congelar filhos" congela a transformação dos
  filhos durante a edição do pai.
- **Copiar/colar na hierarquia:** `Ctrl+C` copia e `Ctrl+X` recorta o objeto
  selecionado (a raiz não é copiada). `Ctrl+V` cola uma cópia profunda
  (componentes incluídos, com id novo): se houver um objeto selecionado, ela
  entra como filho dele; se não houver seleção, entra na raiz. A área de
  transferência é mantida para colar várias vezes; recortar a esvazia ao colar
  (é mover). Colar sobre o próprio objeto ou sobre um dos seus descendentes
  entra na raiz (evita pendurar a cópia na sua própria subárvore).

### Prefabs: reutilizar hierarquias completas

Um **prefab** salva um objeto (raiz) com todos os seus filhos, componentes e
propriedades (nome, tag, Transform) em um arquivo `.prefab` dentro da pasta
`Prefabs/` dos assets do projeto (`src<Projeto>/Prefabs/`, visível no
explorador de conteúdo). Ao instanciá-lo, cria-se uma cópia profunda na cena
com IDs novos; o original não é tocado.

**Criar um prefab**

1. Selecione o objeto raiz na hierarquia (**Hierarquia**).
2. Clique com o botão direito sobre o objeto e escolha **Criar prefab**.
3. Digite o nome e confirme. O arquivo aparece em
   `Prefabs/<nome>.prefab` dentro dos assets do projeto e é listado no
   explorador de conteúdo.

**Instanciar um prefab**

Arraste o `.prefab` do explorador de conteúdo e solte-o:

- sobre a **cena** (viewport): a instância aparece onde o mouse aponta;
- sobre uma **linha da hierarquia** ou sobre o **Inspetor** de um objeto: a
  instância entra como **filha** desse objeto.

A instância fica selecionada e mantém **nome, tag, Transform, hierarquia
completa e todos os componentes** do prefab original. O `.prefab` pode estar
em qualquer pasta do projeto: ele é resolvido pelo caminho, não pelo nome.

### Arrastar arquivos para a cena e para o Inspetor

Qualquer arquivo do explorador de conteúdo pode ser solto na cena: o editor
reconhece o tipo e cria um objeto com o componente correspondente, no ponto do
plano de jogo sob o mouse (z = 0 em 2D, y = 0 em 3D). Enquanto você arrasta,
junto ao cursor aparece o que será criado. Ctrl+Z desfaz a criação.

| Arquivo | Objeto criado |
|---------|---------------|
| `.prefab` | instância do prefab |
| `.obj` `.fbx` `.gltf` `.glb` `.dae` `.3ds` `.blend` ... | objeto com `Model` |
| `.png` `.jpg` `.tga` `.bmp` ... | objeto com `SpriteRenderer` |
| `.wav` `.ogg` `.mp3` `.flac` | objeto com `AudioSource` |
| `.json` de tileset (estilo Tiled) | objeto com `Tilemap` e uma camada de 16x16 |
| `.json` de perfil de partículas | objeto com `EmisorParticulas` |
| `.html` | objeto com `InterfaceComponent` |
| `.cpp` / `.java` | objeto com `Script` (se for solto **sobre um objeto** da cena, o script é adicionado a esse objeto) |

Solto sobre o **Inspetor** (em qualquer parte que não seja um campo próprio de
um componente) ou sobre uma **linha da hierarquia**, o arquivo é aplicado ao
objeto: substitui o caminho do componente desse tipo se ele já o tiver, ou o
adiciona se não.

**Biblioteca de prefabs (`PrefabLibrary`)**

- Ao soltar um `.prefab`, a biblioteca o carrega do disco nesse momento (não
  é preciso atualizar nada à mão): o explorador de conteúdo já mostra o que
  há em `Prefabs/`.
- Ela mantém um **cache em memória** (`std::unordered_map<string, Prefab>`) para
  que instanciar seja instantâneo depois da primeira vez.
- **Validação automática** antes de pôr no cache: rejeita arquivos com magic
  number incorreto, versão incompatível, truncados ou sem objetos
  (numObjetos = 0). Os arquivos inválidos são registrados no console e não
  entram no cache.

**Formato do arquivo (.prefab)**

- Binário, mesmo esquema da serialização da cena (pré-ordem com marcadores
  `=>` / `<=`), mas **só a subárvore do prefab**, não a cena inteira.
- Cabeçalho: magic `0x42415250` ("PREB") + versão `1`.
- Para cada GameObject: state, id, tam, inputName, tag + lista de componentes
  (length + typeName + dados do componente) + filhos recursivos.
- Os componentes usam `ComponentFactory::create()` + `loadComponent()` para
  desserializar (Transform, Color, Model etc.). Componentes desconhecidos
  abortam o carregamento.

**Diferenças em relação a copiar/colar (Ctrl+C / Ctrl+V)**

| Aspecto | Copiar/colar | Prefab |
|---|---|---|
| **Alcance** | Só o objeto selecionado (sem filhos) | Raiz + **todos os descendentes** |
| **Persistência** | Só na sessão atual (área de transferência) | **Arquivo em disco** (`src<Projeto>/Prefabs/`) |
| **Reutilização** | Uma vez por colagem | **Ilimitada** (várias instâncias) |
| **IDs** | Novos a cada colagem | **Novos a cada instanciação** (SceneRegistry) |
| **Fluxo de trabalho** | Rápido, ad hoc | **Predefinido**, versionável, compartilhável |

**Boas práticas**

- Use nomes descritivos: `Enemigo_Base`, `Arbol_Pino`, `Item_Medkit`.
- Para renomear ou excluir um prefab, faça isso no explorador de conteúdo
  (como qualquer outro arquivo): a biblioteca valida o arquivo antes de
  colocá-lo no cache e descarta os corrompidos.
- Se você mover ou renomear a pasta `Prefabs/` pelo explorador, os
  arquivos `.prefab` vão junto.
- Os IDs são regenerados ao instanciar: não colidem com o original nem entre
  instâncias.

---

### Grade do chão

A cena traz um objeto chamado **"Grilla"** com o componente `Grid`: é o chão do
editor e é desenhado sempre que o componente estiver visível e o botão **Grade**
da vista da cena estiver ligado, exceto durante o Jogo, quando é ocultado junto
com as demais ajudas visuais do editor. O seu painel no Inspetor tem só dois
controles:

- **Visível**: liga ou desliga a grade.
- **Cor**: a cor das linhas. A de fábrica é um branco gelo quase branco
  (`0.88, 0.91, 0.89`).

Não há tamanho nem espaçamento: a grade é **infinita** e de densidade fixa
(secundárias a cada unidade, uma linha principal a cada cinco). O círculo em
que ela é desenhada acompanha a câmera e as linhas **esmaecem com a distância**:
opacas até 40 unidades da câmera e desaparecendo por completo no horizonte, a
150 unidades, que também é o limite: além dele nada é desenhado. A renderização
da cena e as pré-visualizações de câmera usam esse mesmo horizonte como limite
radial, com o mesmo esmaecimento até a borda, mesmo que a câmera tenha um
`Far Plane` maior; o valor configurável da câmera não é alterado. Os três eixos
da grade (X vermelho, Y verde, Z azul, as mesmas cores do gizmo) são desenhados
mais grossos e têm o brilho ajustado para sempre se destacarem contra a cor da
grade.

O componente `Grid` pode ser adicionado a qualquer objeto em "Adicionar
componente", mas só é desenhado o **primeiro** objeto da cena que o tiver, e
sempre com a mesma densidade e o mesmo horizonte.

### Guia de eixo (`X` / `Y` / `Z`)

Com um objeto selecionado, `X`, `Y` ou `Z` desenham a reta sobre a qual esse
objeto pode se mover: a tecla pressionada é o eixo que varia e **as outras duas
coordenadas ficam fixas** nas do objeto.

Por exemplo, um objeto em `(3, 2, -5)` e se pressiona `X`: a reta é `(t, 2, -5)`
para todo `t`. Ou seja, o objeto só se desloca em X, e a sua altura (Y) e a sua
profundidade (Z) não mudam. Com `Y` o efeito é o inverso: ficam fixos X e Z.

- Cada eixo tem a sua cor (X vermelho, Y verde, Z azul, as mesmas dos eixos da
  grade e do gizmo) e a reta chega até o **horizonte**, esmaecendo com o mesmo
  critério da grade: opaca perto da câmera e desaparecendo no mesmo ponto onde
  o chão acaba. Assim a guia é lida como um eixo que atravessa a cena inteira,
  não como um palito curto colado ao objeto. Se a cor da grade se parecer com a
  do eixo, o motor ajusta o brilho da guia até que se possa distingui-las.
- É um interruptor: pressionar duas vezes a mesma tecla a desliga. Ao ativá-la
  ou desligá-la aparece um aviso na barra de estado dizendo qual guia ficou
  ligada e sobre qual eixo o objeto pode se mover. Ela também se desliga
  sozinha ao selecionar outro objeto, ao ocultar as interfaces com `E` e ao
  voltar ao menu com `Escape`.
- Com a guia ativa o gizmo **não é ocultado**: fica só a seta do eixo
  escolhido, que é o ponto de pega. Arraste essa seta e o objeto se move por
  esse único eixo, sem sair da reta.
- Escolher outra operação do gizmo (`1`/`T`, `2`/`R`, `3`/`U`) desliga a guia:
  se o usuário pede para girar, escalar ou mover nos três eixos, o "só este
  eixo" já não se aplica.
- `G` alterna entre **mundo** (a reta segue o eixo do mundo) e **local** (a
  reta segue o eixo do objeto, girada com ele), igual ao gizmo. A escala do
  objeto não alonga a reta.
- Só aparece no viewport principal, não nas pré-visualizações de câmera, e
  não precisa de `Ctrl` (`Ctrl+Y`/`Ctrl+Z` continuam sendo refazer/desfazer).

---

### Skybox (cubemap de seis faces)

O componente `Skybox` substitui o céu em degradê por uma imagem de seis faces.
Ele é adicionado em "Adicionar componente"; não há limite de quantos Skybox
pode haver na cena, mas o desenhado é o **primeiro objeto visível** que o
tiver, igual ao `Grid`.

- **Visível**: liga ou desliga o cubemap. Desligado, ou com um campo sem
  atribuir, volta a ser desenhado o céu em degradê da seção 12.
- Seis campos de texto com o caminho de cada face: `Face +X (direita)`,
  `Face -X (esquerda)`, `Face +Y (cima)`, `Face -Y (baixo)`, `Face +Z (frente)` e
  `Face -Z (trás)`. Os caminhos são **relativos ao projeto** e são salvos
  relativos à raiz de assets, como a malha, as texturas e o script: a cena
  continua válida se você renomear ou mover o projeto inteiro, e as referências
  se atualizam sozinhas se você mover ou renomear uma face pelo explorador. Um
  caminho escrito com `/` ou `\` indistintamente também funciona. Os formatos
  aceitos são os que o motor de imagens carrega (PNG, JPG, TGA, BMP, PSD, HDR).
- **Escolher o arquivo com o explorador**: cada campo tem um botão `...` que
  abre um seletor dentro do editor, com as pastas primeiro e um filtro de
  texto. Ele começa na pasta da face que você está editando (se não tiver
  caminho, na raiz de assets do projeto), navega-se com clique duplo ou com o
  botão `Acima`, e escolhe-se com clique duplo ou com o botão `Escolher`. Não é
  preciso digitar nem lembrar o caminho.
- **Arrastar e soltar**: você também pode arrastar o arquivo do explorador e
  soltá-lo diretamente sobre o campo da sua face, como a malha e o script.
- O painel avisa sobre as duas condições que fazem o motor descartar o cubemap
  sem explicar nada na tela: quantas faces ainda faltam atribuir, e se alguma
  não tem o mesmo tamanho da `+X`. Quando isso acontece, ele informa a resolução
  de cada uma. A medida é feita em **pixels**, como a verificação do render, e
  lendo só o cabeçalho do arquivo: a imagem não é decodificada. O tamanho do
  arquivo não é comparado, porque duas imagens idênticas com compressão
  diferente pesam diferente sem terem dimensões diferentes.
- As seis faces devem ter o **mesmo tamanho**: se uma faltar, não puder ser
  lida ou não coincidir com as demais, o motor avisa uma vez por conjunto de
  faces e desenha o degradê no lugar.
- A imagem é decodificada e enviada à placa de vídeo **uma única vez** por
  conjunto de faces; ela é enviada de novo só se algum caminho mudar ou algum
  arquivo for reescrito, então editar a cena com um Skybox carregado não tem
  custo extra por frame.
- O cubemap **acompanha a câmera**: é desenhado como se estivesse a uma
  distância infinita, de modo que **se deslocar** não o aproxima nem o afasta,
  mas **girar** sim o percorre, então as nuvens e o sol são vistos do ângulo
  certo conforme para onde você olha. É isso que faz um céu com imagem parecer
  um céu e não um papel de parede. Ele aparece tanto no viewport principal
  quanto nas pré-visualizações.

### Sombras (sombra projetada por uma luz)

O componente `Sombras` é adicionado **ao mesmo objeto que tem a luz** e diz a
ela que projete sombra sobre a cena. O motor desenha a cena do ponto de vista
da luz, guarda essa profundidade em um mapa e, ao desenhar as malhas, consulta
o mapa para escurecer o que fica encoberto.

- Só é oferecido em objetos **3D que já têm uma luz**; o painel aparece no
  Inspetor desse objeto.
- **Projeta sombra**: liga ou desliga a sombra dessa luz. Desligada, a luz
  continua iluminando igual, só que sem sombra.
- **Resolução**: lado do mapa de sombras em pixels (de 256 a 4096). Um mapa
  maior dá bordas mais nítidas em troca de mais memória e mais tempo de
  desenho.
- **Viés**: quanto o ponto que recebe a sombra se aproxima da luz, em unidades
  do mundo, antes da comparação. Sem ele, a própria superfície que projeta a
  sombra faz sombra em si mesma (a "acne" das sombras). O valor padrão (0,03)
  serve para quase qualquer cena: se a sombra sair pontilhada, aumente um
  pouco; se as sombras se descolarem dos objetos, diminua. As cenas salvas com
  versões anteriores usam o valor padrão.
- **Intensidade**: quanto a área em sombra escurece. 0 deixa a sombra sem
  efeito e 1 a deixa completa.
- **Raio** (só luz direcional): metade do lado da área com sombra. A sombra
  cobre uma caixa de lado `2 * raio` centrada no ponto que a câmera olha, sobre
  o chão mesmo com a câmera alta: um raio grande cobre mais cena, com menos
  resolução efetiva. O enquadramento se ajusta à grade de texels do mapa, então
  a sombra não "treme" ao mover a câmera.
- **Distância** (spot e pontual): alcance da sombra, em unidades a partir da
  luz.

Cada tipo de luz usa a sua projeção:

- **Direcional**: ortográfica, centrada no que a câmera olha; a sua
  profundidade abrange a cena inteira, então o que está longe em direção à luz
  também projeta.
- **Spot**: perspectiva que cobre o cone da luz (o seu ângulo de corte).
- **Pontual**: um cubemap de 6 faces que guarda a distância até a luz, com
  filtragem suave na borda.

Projetam sombra os objetos com `Model` (a mesma malha que se vê) e os
terrenos. O que fica fora do volume de uma luz não é desenhado no seu mapa. Na
borda da área da direcional e perto do alcance de spot e pontual a sombra se
esvai em vez de cortar de repente.

O viés cresce nas superfícies inclinadas em relação à luz e o ponto consultado
é deslocado cerca de um texel do mapa ao longo da normal: assim a acne é
evitada sem descolar a sombra dos objetos, a qualquer distância da luz.

Limite do motor:

- No máximo **4 mapas de sombra** ao mesmo tempo. Se houver mais luzes com
  sombra, as que ficarem de fora são avisadas no console (as 4 primeiras são as
  que projetam).

A sombra é da luz que a tem: se houver duas luzes na cena, cada uma sombreia
só o que ela ilumina.

### Terreno (alturas, camadas, buracos e pincéis)

O componente `Terreno` desenha um chão grande a partir de um mapa de alturas,
no estilo do Unity. Os dados pesados (alturas de 16 bits, pintura das
camadas e buracos) ficam num arquivo `.ftern` do projeto; a cena guarda o
caminho, as medidas e as camadas.

- **Criar:** adicione **Terreno** a um objeto 3D. Em **Gerar** escolha o tipo
  (montanhas, colinas, ilha, deserto, planalto, vulcão ou planície), a
  resolução (2^n + 1 vértices por lado, de 33 a 4097), o tamanho e a semente,
  e clique em **Gerar terreno**; **Criar plano** cria um terreno plano na altura
  de **Nível do plano** (por padrão a metade da altura, assim dá para afundar
  o chão com **Rebaixar** além de elevá-lo). O
  arquivo fica em `Terrenos/<objeto>.ftern` dentro dos assets do projeto.
  Também é possível soltar um `.ftern` existente no campo **Arquivo .ftern**.
- **Vértices:** em **Dados**, **Vértices por lado** muda a quantidade de
  vértices de um terreno já criado (de 33 a 4097) sem gerá-lo de novo:
  escolha o valor e clique em **Aplicar**. As alturas são reamostradas; a
  pintura e os buracos são mantidos. Com menos vértices o relevo perde
  detalhe; desfaça com Ctrl+Z.
- **Medidas:** largura, altura e comprimento em unidades locais. O
  `Transform` posiciona, gira e escala o terreno como qualquer objeto.
- **Camadas:** uma lista de camadas de pintura que começa com quatro (grama,
  rocha, areia e neve). **Adicionar camada** acrescenta outra no fim (até 256)
  e **Remover camada**, dentro de cada uma, a apaga: sua pintura passa para as
  outras camadas. Adicionar e remover se desfazem com Ctrl+Z. Cada camada tem
  um **Nome**, uma cor e, se quiser, uma textura que se repete a cada
  **Tamanho da textura** unidades; a cor a tinge. Nas encostas a textura
  também é projetada pelos lados para não esticar. Cada camada ocupa um byte
  por texel no `.ftern`, em grupos de 4.
- **Pincéis:** com o painel expandido, escolha um pincel e pinte sobre o
  terreno com o clique esquerdo. **Elevar** e **Rebaixar** sobem ou afundam o
  chão; **Definir altura** o leva até a **Altura** escolhida (Ctrl + clique
  pega a altura do ponto); **Suavizar** faz a média de cada ponto com os
  vizinhos; **Pintar** aumenta o peso da **Camada** escolhida; **Buraco**
  recorta o terreno (não é desenhado nem colide; serve para a entrada de uma
  caverna feita com um modelo, pois um terreno de alturas não pode ter teto) e **Tapar** fecha os buracos.
  **Raio**, **Força** e **Dureza** (a parte do raio com efeito pleno) são
  ajustados no painel. Shift inverte o pincel, `[` e `]` diminuem e aumentam o
  raio e Esc o solta. Ctrl+Z desfaz um traço inteiro.
- **Salvar:** as alterações ficam na memória até **Salvar dados** ou até
  salvar a cena, que também grava o `.ftern`.
- **Nível de detalhe:** perto da câmera o terreno é desenhado com todo o
  detalhe e longe com menos triângulos; a passagem entre níveis é gradual, sem
  saltos. **Distância de detalhe** define até onde chega o detalhe completo
  (0 = automática).
- **Colisão:** adicione **TerrenoCollider** e um `RigidBody` (veja a seção 7).
- **Sombras:** o terreno recebe e projeta sombras das luzes com o
  componente `Sombras`; a luz passa pelos seus buracos.

## 5. Desfazer / refazer operações do editor

Todas as operações do editor são encapsuladas em comandos (padrão Command) que
permitem desfazer e refazer. `EditorController` possui um `GestorComandos` que
mantém duas pilhas (desfazer/refazer) com no máximo 50 entradas; cada nova ação
invalida a pilha de refazer.

| Ação | Comando que a envolve |
|---|---|
| Criar objeto | `CrearObjetoComando` |
| Excluir objeto | `BorrarObjetoComando` |
| Duplicar objeto (colar) | `DuplicarObjetoComando` |
| Mudar o pai (arrastar na hierarquia) | `ReparentarComando` |
| Modificar transform (posição/rotação/escala) | `TransformComando` |
| Adicionar componente | `AgregarComponenteComando` |
| Remover componente | `QuitarComponenteComando` |
| Ajustar uma variável de um componente | `AjustarVariableComando` |
| Alterar a etiqueta (tag) de um objeto | `EstablecerTagComando` |
| Limpar cena (excluir todos os objetos que não são a raiz) | `LimpiarEscenaComando` |

**Atributos dos comandos:** cada comando captura o estado antes de alterá-lo
(posição do pai, id do objeto, transform anterior, componentes) e o guarda por
valor para poder restaurá-lo exatamente. A raiz da cena (id=0) fica excluída
de excluir/limpar por design.
Os comandos alteram pela porta do editor (`EditorController`): eles
desregistram e registram de novo os corpos na física e limpam a seleção, então
o desfazer nunca deixa corpos fantasmas no mundo. Ao entrar ou sair de uma
simulação o histórico é limpo (os ids guardados caducam com a restauração).

**Mover um objeto com o gizmo também pode ser desfeito:** ao iniciar um
arrasto tira-se uma foto do transform e, ao soltá-lo, registra-se **um único**
`TransformComando` com o estado inicial e o final (não um por frame), então
`Ctrl+Z` devolve o objeto para onde estava antes do movimento. Um clique no
gizmo sem arrastar não gera histórico.

**Aviso na barra de estado:** `Ctrl+Z` e `Ctrl+Y` deixam uma mensagem
momentânea (4 s) com a descrição do comando aplicado, por exemplo
`Desfazer: Transformar: Cubo`, ou `Nada para desfazer` / `Nada para refazer` se
a pilha estava vazia: o atalho nunca falha em silêncio.

**Limitação conhecida:** arrastar o *offset local de um colisor* (o gizmo que
edita o componente, não o transform do objeto) ainda não gera comando.

---

## 6. Assets por arrastar e soltar

### 6.1 Mover e copiar dentro do explorador

O painel **Conteúdo** mostra o nome da pasta exibida na sua barra
superior (passe o mouse por cima para ver o caminho completo). Há duas vistas
da mesma árvore -- a grade dessa janela e a árvore da esquerda -- e arrastar um
arquivo ou uma pasta serve para as duas:

| Destino ao soltar | Resultado |
|---|---|
| Uma célula de **pasta** da grade | Move o item para dentro dessa pasta |
| Uma linha de **pasta** da árvore | Move o item para dentro dessa pasta |
| O espaço vazio da grade | Move o item para a pasta que está sendo exibida |

Soltar sobre uma linha da árvore **sempre move** (recortar e colar): na
direção da árvore não há opção de cópia, com ou sem Ctrl. Dentro da grade
—sobre uma célula de pasta ou sobre o espaço vazio— segurando `Ctrl` (ou `Cmd`
no macOS) o arrasto **copia** em vez de mover; a dica indica qual dos dois vai
acontecer antes de soltar.

Ao mover, as referências da cena que apontavam para o caminho anterior
(malhas, texturas, fontes de script) são atualizadas na hora e a cena é salva;
copiar não muda nenhum caminho, então não há nada a reescrever. O
`SceneAssets.json` é regenerado com o salvamento.

Dois casos são rejeitados de propósito, sem tocar no disco:

- **Destino ocupado:** se a pasta de destino já tiver um item com esse nome, o
  movimento é cancelado e o original fica intacto. Nada é sobrescrito.
- **Pasta dentro de si mesma:** soltar `Assets` sobre `Assets/Modelos` (ou
  sobre ela mesma) é cancelado, tanto ao mover quanto ao copiar. Se fosse
  permitido, a cópia encontraria a si mesma enquanto avança e deixaria a árvore
  pela metade no disco.

### 6.2 Arrastar um asset para um componente

O explorador de arquivos (árvore + grade) emite o payload ImGui `ARCHIVO_PATH`
(caminho completo do asset) ao arrastar. Receptores do editor:

| Destino ao soltar | Componente | O que salva |
|---|---|---|
| Linha **Malha** do painel Modelo | `Model` | caminho completo (buffer 4096) |
| Painel **Script** do Inspetor | `Script` | caminho completo da fonte (`std::string`) |
| Painel **Fonte de áudio** do Inspetor | `AudioSource` | caminho do arquivo de áudio |
| Painel **Música** do Inspetor | `Musica` | caminho da faixa (é adicionada à lista) |
| Campo **Interface** do InterfaceComponent | `InterfaceComponent` | caminho do `.html` (não atribui se não for `.html`) |
| Painel **Tilemap** do Inspetor | `Tilemap` | caminho do tileset JSON (não atribui se não validar) |
| Painel **Prefab** do Inspetor | `Prefab` | instancia o prefab completo (hierarquia + componentes) |

Todos os receptores guardam o valor em `std::string` ou em buffers de pelo
menos 4096 bytes, de modo que caminhos longos não são truncados (o componente
`Model` era o único com buffer de 100 e foi ampliado para 4096).

**Como usar:**

1. Copie os seus assets para as pastas do projeto (ou crie-as com "Nova pasta" /
   "Novo arquivo"); o FileSystemWatcher reescaneia ao detectar mudanças externas.
2. Selecione o objeto e arraste o asset sobre o controle correspondente do
   painel do componente ("Arraste um modelo", campo Fonte do script, botão da
   fonte de áudio, área de faixas da Música, dropdown de Interface).
3. A cena salva o caminho; ao recarregar ele é resolvido de novo.

**Modelos 3D (.obj/.fbx/... suportados pelo Assimp):**

1. Na hierarquia (**Hierarquia**), selecione o objeto que terá o
   modelo ou crie-o (clique direito → **New GameObject**).
2. **Add Component → Model**: aparece o painel **Model** do Inspetor com o
   botão "[Arraste um modelo]".
3. Arraste o arquivo `.obj` do explorador e solte sobre esse botão: o painel
   salva o caminho e o modelo é desenhado na cena com o transform do objeto.
4. Se não aparecer, verifique se a câmera aponta para o objeto e se o objeto
   tem um **Transform** com a escala/posição esperadas.

Importante: soltar um `.obj` (ou qualquer asset) sobre o painel **Conteúdo**
só o move ou copia entre pastas do projeto; **não o coloca na cena**. Para
instanciá-lo como modelo 3D use o painel **Model** do objeto em **Objetos
selecionados** (acima).

**Instanciar um prefab por arrastar e soltar:**
1. No explorador, localize um arquivo `.prefab` na pasta `Prefabs/` dos assets
   do projeto.
2. Arraste-o e solte-o sobre qualquer objeto do painel **Hierarquia**
   (a hierarquia da cena).
3. A instância é criada na raiz da cena e selecionada automaticamente.

 **Criar e pintar um Tilemap:**

 1. **Prepare o tileset**: basta a imagem (PNG, JPG...) com os tiles em grade.
    Ao soltá-la no painel do Tilemap, o tamanho do tile é solicitado e
    `<imagem>.tileset.json` é gerado ao lado. Também serve um `.json` no estilo
    Tiled feito à mão, com `image` (caminho relativo ao PNG),
    `tilewidth`/`tileheight`, `imagewidth`/`imageheight`, `margin`/`spacing`
    opcionais e `tiles[]` com a propriedade `solid: true` nos tiles que devem
    colidir.
 2. Arraste o `.json` do tileset do explorador para a **cena**: cria-se um
    objeto com `Tilemap`, esse tileset e uma camada de 16×16. (Também é
    possível criar um objeto, fazer **Adicionar componente → Tilemap** e soltar
    o `.json` ou a imagem no painel.)
 3. No **painel Tilemap do Inspetor**, seção **Camadas**: escolha a camada
    ativa ou adicione outra com a sua largura × altura; **Vis** a oculta e
    **Col** a marca para colisão.
 4. **Enquanto o painel Tilemap estiver expandido, o pincel está ativo**: o
    objeto mantém o foco (um clique na cena não o desseleciona) e você pinta
    direto na cena. Recolher o painel ou clicar em **Sair do pincel** (ou
    **Esc**) o desativa; escolher um tile da **Paleta** ou **Voltar a pintar**
    o reativa.
 5. Ferramentas: **Pincel** (clique ou arrasto), **Borracha**, **Preenchimento**
    (preenche a região contígua igual) ou **Retângulo** (arraste de um canto ao
    outro).
 6. **Shift + arrastar** seleciona um retângulo de células e **Ctrl+D** apaga
    essa seleção (Esc a solta). A célula sob o mouse e a borda da camada são
    marcadas na cena. Cada traço e cada exclusão são desfeitos inteiros com
    **Ctrl+Z**.
 7. Para colisão física: **Add Component → TilemapCollider** (requer um
    Tilemap no mesmo objeto) → no painel dele clique em **Recarregar colisão**
    (reconstrói as caixas a partir dos tiles sólidos atuais).

### 6.3 Trazer arquivos do sistema operacional

O explorador do editor também aceita arquivos e pastas que vêm de **fora** do
projeto: do explorador de arquivos do sistema ou da área de transferência do
sistema.

| Como | Onde cai |
|---|---|
| **Arrastar** arquivos do explorador do sistema sobre a janela do editor | São copiados para a pasta exibida no painel **Conteúdo** |
| **Ctrl+V** com a janela **Conteúdo** em foco | São copiados para a pasta exibida |

Detalhes que convém saber:

- **O destino é a pasta visível**, a que aparece na barra superior da janela.
  Se não houver nenhuma pasta visível, o arrasto é ignorado.
- **Nada é sobrescrito.** Se a pasta de destino já tiver um arquivo com esse
  nome, o novo recebe um nome livre: `notas.txt`, `notas (1).txt`,
  `notas (2).txt`... O arquivo que já estava mantém o seu conteúdo. É a mesma
  política que o explorador do sistema aplica.
- **As pastas são copiadas inteiras**, com todo o seu conteúdo.
- **O resultado é avisado na barra de estado** (aba *Registro* do Console), tanto se a
  importação funcionou quanto se algum item não pôde ser copiado. Um item que
  falha não impede que os demais sejam copiados.
- Importar não muda nenhum caminho da cena (nenhum asset muda de lugar), então
  a cena não é reescrita nem salva sozinha.
- Copiar uma **pasta** faz a árvore de pastas da esquerda ser atualizada;
  copiar só arquivos não precisa, porque os arquivos não aparecem na árvore.

**Limitações por plataforma:**

- No **Windows** a área de transferência de arquivos é uma lista de caminhos do
  shell: `Ctrl+V` funciona com o que foi copiado ou recortado no explorador de
  arquivos.
- No **Linux** a área de transferência de arquivos é texto (`text/uri-list`).
  Depende de o explorador do sistema deixá-la disponível: se não houver nada, o
  motor avisa "A área de transferência do sistema não tem arquivos." em vez de
  falhar. Arrastar arquivos sobre a janela funciona em qualquer desktop.
- Em uma máquina **sem desktop** (um servidor) não há área de transferência: o
  motor informa isso e continua funcionando normalmente.

---

## 7. Física

- Colisores de esfera, cubo, malha ou `TilemapCollider` (caixas por trecho de
  tiles sólidos); com `RigidBody` participam da simulação do Bullet. Só simula em **Depuração** ou **Jogo**: na edição o
  gizmo move o objeto e o motor sincroniza colisor/corpo/objeto com a matriz
  global composta do dono, para que mover um colisor não dessincronize o corpo.
- `TerrenoCollider` pega a forma do `Terreno` do mesmo objeto, dividida em
  blocos: os blocos sem buracos usam um heightfield do Bullet e os que têm
  buracos uma malha sem as células perfuradas. É só estático (o `RigidBody` é
  simulado com massa 0) e os pincéis refazem só os blocos que tocam. A
  colisão não usa todo o detalhe do desenho: pega uma altura a cada 2, 4, 8
  ou 16 pontos até que as células meçam no máximo 0,5 m (um terreno com
  células de 0,5 m ou maiores colide com todos os seus pontos). Assim um
  terreno muito detalhado não freia a física: há muito menos triângulos para
  testar debaixo de cada corpo.
- Cada colisor tem **Visível na cena**, que mantém o seu wireframe visível como
  ajuda de depuração mesmo que o objeto não esteja selecionado. A opção é salva
  com a cena e não depende do gizmo do offset.
- **Ativo** no `RigidBody` habilita ou pausa a participação desse corpo no
  Bullet. O estado é salvo com a cena; as cenas anteriores carregam os corpos
  como ativos.
- Painel `RigidBody`: **Massa** (`0` = estático), **Usa gravidade** + **Escala
  da gravidade** (multiplica a gravidade global: `1` = igual, `0` = flutua),
  **Fricção** de contato (`0` = desliza) e **Travar posição/rotação** por eixos
  X/Y/Z. Tudo é salvo com a cena; as cenas anteriores usam os valores padrão
  (queda normal, fricção `0.5`, sem travas).
- A **gravidade global** do mundo começa em `(0, -9.81, 0)` (a da Terra, em
  m/s^2), pode ser alterada (também por scripts) e é reaplicada a cada corpo
  conforme a sua escala quando muda. Até a versão anterior ela começava em
  `(0, -1, 0)`: um jogo que dependa dessa queda lenta pode fixá-la com
  `fijarGravedadGlobal(0, -1, 0)` ao começar.
- A simulação avança com um **passo fixo** (60 por segundo por padrão): se um
  frame demora mais, são feitos vários passos (até 8 por padrão) para que o
  tempo simulado acompanhe o real. Os dois valores são alterados em
  **Desempenho do projeto** (Física). Se um frame precisa de mais passos que o
  limite, as estatísticas da vista avisam: a simulação vai mais devagar que o
  relógio. Ali também se desliga o repouso dos corpos parados e o **chão
  invisível** (um plano em y = -1 debaixo de tudo, ligado por padrão).
- O casco de um **MallaCollider** guarda só os vértices de fora do modelo (a
  forma é a mesma e cada contato custa menos). Com **Simplificar os cascos de
  MallaCollider** (ligado por padrão), um casco com mais de 64 vértices
  é trocado por um aproximado de poucas faces: cerca de 15 vezes mais barato,
  com uma forma quase igual.
- **Camadas de colisão**: cada RigidBody escolhe sua **Camada de colisão** (0 a
  31) e em **Desempenho do projeto** (Física > Camadas de colisão) as camadas
  recebem nome e se marca quais colidem entre si. Duas camadas desmarcadas se
  atravessam e nem chegam a ser comparadas, então também economiza tempo. Os
  colliders sem RigidBody e o chão invisível são da camada 0.
- **Colisão contínua (CCD)** no RigidBody: um corpo muito rápido (uma bala) pode
  pular de um lado ao outro de uma parede fina entre dois passos. Com
  **Sempre** o percurso é verificado em cada passo; com **Automático**, só quando
  avança mais de meio raio em um passo. Desligado por padrão.
- **Pode dormir** (ligado por padrão): desligado, esse corpo nunca entra em
  repouso mesmo parado (útil se um script o move sem tocá-lo).
- Um RigidBody que usa camada, CCD ou não pode dormir é salvo em um formato novo
  que as versões anteriores do motor não leem; um que não usa nada disso é
  salvo como antes.
- **A partir dos scripts** (serviços v29): `raycastCapas(...)` funciona como
  `raycast`, mas só toca as camadas de uma máscara (`mascaraDeCapa("Enemigos") |
  mascaraDeCapa("Paredes")`); `cuerpoDormido(objeto)` e
  `despertarCuerpo(objeto)` leem e interrompem o repouso; o evento **PasoFijo**
  (`alPasoFijo` em C++, `Eventos.alPasoFijo` em Java/Kotlin) roda em cada
  subpasso da física, para forças que não dependam dos quadros por segundo;
  `calidadPerfil()` e `calidadFijarPerfil("bajo")` mudam o perfil de
  qualidade enquanto dura a partida (não é salvo no projeto).
- Enquanto o gizmo é manipulado, `stepSimulation` é pausado (a gravidade poderia
  "ejetar" o objeto); ao soltar, a simulação continua.
- Gizmo de física dedicado para o colisor ativo.

---

## 8. Áudio

- Os arquivos de áudio são referenciados **pelo caminho**: não há catálogo nem
  pasta reservada. O arquivo pode estar em qualquer pasta dentro de
  `src<projeto>/` (wav/ogg/mp3/flac).
- Adicione `AudioSource` a um objeto e **arraste o arquivo de áudio** do
  explorador de arquivos para o painel do componente, como se faz com os
  scripts. O painel mostra o caminho atribuído; se o arquivo arrastado não for
  um formato de áudio, o motor informa no log e não o atribui.
- Ajuste volume, loop, "reprodução automática" e **Espacial (3D)**: marcado, o
  som toca a partir da posição do objeto e é atenuado com a distância até a
  câmera ativa; desmarcado, toca de forma global (2D), igual em toda a cena. Em
  Depuração e Jogo, o `AudioEngine` reproduz o arquivo na sua thread de áudio.
- O caminho é salvo na cena **relativo** a `src<projeto>/`: ao mover ou
  renomear o projeto inteiro, a cena continua funcionando. No jogo exportado ele
  é resolvido em relação à pasta do jogo (para lá é copiado todo o
  `src<projeto>/`).
- Se o arquivo não existir, o motor avisa no log e não reproduz: o componente
  fica sem som.

### 8.1 Música: lista de faixas

- Adicione `Musica` a um objeto e **arraste os arquivos de música** para o
  painel: cada um é adicionado à **lista ordenada** de faixas do componente. O
  arquivo pode estar em qualquer pasta dentro de `src<projeto>/`, como os
  efeitos sonoros.
- A ordem da lista é a ordem em que tocam: `^` e `v` movem uma faixa e `x` a
  remove.
- Ajuste **Volume**, **Transição (s)** (quanto dura a passagem entre duas
  faixas), **Repetir a lista** (ao terminar a última volta à primeira) e
  **Reproduzir ao ativar**.
- Em Depuração e Jogo o motor reproduz a primeira faixa e, quando ela acaba,
  passa para a seguinte com uma transição cruzada. O botão **Reproduzir** do
  inspetor inicia a lista a qualquer momento; **Parar** a interrompe com a
  mesma transição.
- A lista é salva na cena **relativa** a `src<projeto>/`, como o caminho do
  `AudioSource`: ao mover ou renomear o projeto inteiro ela continua
  funcionando, e no jogo exportado é resolvida em relação à pasta do jogo.

---

## 9. Interfaces de jogo (HUD)

Esta seção descreve a interface **web** (uma página `.html` dentro do jogo). A
interface **nativa**, que o motor desenha sem navegador no meio, está na seção 21.

- Adicione `InterfaceComponent` a um GameObject e arraste um arquivo `.html`
  para o campo do inspetor. O `.html` referencia o seu CSS e o seu JS por
  caminhos relativos, como qualquer outro asset do projeto.
- O inspetor permite configurar: **Ativa** (se a interface entra no HUD),
  **Âncora** (nove posições em relação à área de jogo), **Deslocamento** a
  partir da âncora, **Tamanho automático** (o que o CSS do `.html` define) ou
  um **Tamanho** fixo, e **Z** (ordem de empilhamento entre várias interfaces).
- A cena reúne as interfaces ativas e as ordena por z para o overlay do jogo,
  diante da câmera principal. O overlay aparece no jogo exportado e, no editor,
  durante o modo jogo (Play).
- **Posicionamento**: a **Âncora** escolhe o canto, a borda ou o centro da tela
  em que a vista se apoia, e o **Deslocamento** a move a partir dali em pixels
  (x para a direita, y para baixo). Com **Tamanho automático** a vista ocupa a
  tela inteira e a âncora não muda nada.
- **Entrada no jogo**: o mouse (movimento, botões e roda) chega à interface de
  maior z que está sob o cursor, em coordenadas da página, e essa interface
  recebe o foco do teclado. No editor, com o mouse sobre um painel, a interface
  não recebe entrada.
- A janela acoplável **Vista da interface** mostra a vista web da interface do
  objeto selecionado (pré-visualização do editor): mouse e roda funcionam sobre
  a pré-visualização e o foco segue o mouse. Fora do modo jogo, a
  pré-visualização recebe o estado que os scripts definem. Sem backend web real,
  a janela avisa que não há textura.
- **Recarga a quente**: ao salvar o `.html` em um editor externo, a vista se
  recarrega sozinha no frame seguinte (por `mtime`), sem mexer no componente.
- O motor web é o CEF (Chromium): é compilado com `-DFUNSHI_CEF=ON` (requer
  `-DFUNSHI_WEBUI=ON`, que vem ativado por padrão). Sem CEF o motor continua
  rodando com as vistas sem textura (backend nulo): o ciclo e os scripts
  funcionam igual, só não se desenha nada.
- Um script pode manipular uma interface: declare um campo `InterfaceComponent*`
  com `REFLECT_COMPONENTE(campo, "InterfaceComponent")` e **arraste a
  interface** do inspetor dela para o campo (como com um objeto); no inspetor da
  interface há um botão que serve de origem do arrasto. No script, com o handle
  do campo ou `servicios->interfazDeObjeto("nombre")`, muda-se a visibilidade,
  define-se o estado que a página recebe (`interfazEstablecerEstado` /
  `interfazEstablecerValor`) e lê-se a saída que a página devolve
  (`interfazValor`). Veja a tabela de serviços da seção 13.4.

---

## 10. Câmeras

- `CameraComponent` com **pré-visualizações ao vivo** (render em FBO); detalhes
  completos em [CAMARAS_VISTAS_PREVIAS.pt.md](CAMARAS_VISTAS_PREVIAS.pt.md).
- "Usar" no painel da câmera a marca como ativa; o id é salvo na configuração
  do projeto (`ConfiguracionProyecto.json`), com padrão automático se o id não
  existir mais ao carregar.

---

## 11. Salvar e abrir cenas

O salvamento é feito pela barra de menu da cena. As cenas são binárias
(`Memory/Binarios/Scene`), com serialização em pré-ordem e marcadores `=>`/`<=`
que recuperam a hierarquia completa (pais e filhos) de forma recursiva. Ao
iniciar, o editor recupera a cena do projeto.

Cada cena tem um objeto raiz automático chamado **"Scene"** (tipo
`ObjetoEscena`, sem geometria) que agrupa como filhos todas as entidades
(objetos, luzes, câmeras). Objetos criados sem pai explícito ficam pendurados
nessa raiz. A raiz não aparece na lista plana do inspetor, mas estrutura a
hierarquia e é serializada (id 0).

> As cenas ainda não têm versionamento (pendente no roadmap); ao mudar o
> formato binário de um componente, as cenas antigas podem ler campos
> truncados com segurança (os leitores limitam com `std::min`), mas o valor
> longo se perde.

### Salvar o projeto no git

**Arquivo > Git do projeto** salva versões do projeto com o git do sistema e o envia ao GitHub. Se o git não estiver instalado, a janela avisa (instale-o em git-scm.com).

- **Ativar o git no projeto** cria o repositório na pasta do projeto (ramo `main`) com um `.gitignore` que deixa de fora os arquivos da sessão do editor (`Memory/Diagnosticos`, `Memory/papelera`, `imgui.ini`, o histórico de desfazer e as capturas) e um `.gitattributes` que marca cenas e imagens como binárias. As cenas (`Memory/Binarios`), os scripts e os assets entram no repositório.
- Na primeira vez pede um **nome e um e-mail** para assinar os salvamentos; eles ficam guardados só nesse projeto.
- **Salvar versão** salva a cena e o projeto (como Ctrl+S) e depois todas as alterações no git com a mensagem escrita.
- **Conectar ao GitHub**: com o [GitHub CLI](https://cli.github.com) (`gh`) e a sessão iniciada, **Criar repositório no GitHub** cria-o com o nome do projeto (privado por padrão), conecta e envia tudo. Sem `gh`, crie um repositório vazio na web e cole o endereço (`https://github.com/usuario/jogo.git` ou `git@github.com:usuario/jogo.git`).
- **Enviar** e **Trazer alterações** usam as suas credenciais do git de sempre (o assistente de credenciais do sistema ou as chaves SSH): o motor não guarda senhas e rejeita um endereço com usuário e senha dentro. Trazer só aceita alterações que não se misturam com as suas; depois é preciso abrir o projeto de novo.
- Com o jogo rodando no editor nada é salvo nem trazido.

Projetos com muitos assets grandes crescem rápido no git; para esses convém o [Git LFS](https://git-lfs.com).

### 10.1 Exportar jogo (distribuição standalone)

Menu **Arquivo > Exportar jogo** (barra superior do editor). Abre um diálogo
modal para configurar a exportação. O diálogo mostra de qual projeto se
exporta (o projeto ativo naquele momento):

| Campo | Descrição |
|---|---|
| **Nome do executável** | Nome do binário final (sem extensão). |
| **Nome do projeto exportado** | Nome da pasta em `FunshiEngine-DATA/Exportaciones/`. |
| **Plataforma de destino** | A que a máquina suportar: no Windows, **Windows (nativo)** (sai um `.exe` com as suas DLL ao lado); no Linux, **Linux (nativo)** ou **Windows (compilação cruzada MinGW)** (se o toolchain cruzado estiver instalado). |

Ao clicar em **Exportar**, o motor:

1. Gera um projeto CMake temporário com `BUILD_RUNTIME=ON`: só a biblioteca do
   motor (sem executável do editor nem testes) e exportação com suporte a
   scripts Java via JNI (`FUNSHI_JAVA=ON`; os scripts `.java` do projeto vão
   junto e são executados em tempo de execução).
2. Compila a biblioteca e o executável do jogo. O binário usa um ponto de
   entrada dedicado (`main_juego.cpp`) que NÃO inclui código do editor
   (GUIManager, MenuGUI, painéis): só o runtime do jogo (cena, física,
   scripts, render, entrada). Ao iniciar, ele lê `JuegoExportado.json` ao seu
   lado e entra direto no modo jogo.
3. Empacota em `FunshiEngine-DATA/Exportaciones/<nome>/` com estrutura
   **simplificada** (sem replicar a hierarquia do editor):
   - Executável (`<nome>.exe` no Windows, `<nome>` no Linux).
   - `Assets/` diretamente na raiz (modelos, texturas etc.).
   - `scenes/` com a cena do projeto (`Scene.db` e `SceneDir/`).
   - `scripts/` com as fontes do usuário (C++ e Java).
   - `cache/` com os binários compilados dos scripts (se existirem).
   - `include/` com os cabeçalhos do motor para compilar scripts em tempo de execução.
   - `lib/` com as `.so` do sistema no Linux; no Windows as DLL ficam junto ao `.exe`.
   - `JuegoExportado.json` (metadados do projeto).

> O jogo exportado **leva consigo as DLL de que depende**: o exportador as lê
> da tabela de importações do binário (e das que essas importam, por sua vez) e
> as copia da pasta do toolchain (o runtime de C++ e as bibliotecas com que o
> motor é vinculado). Assim o jogo inicia em outra máquina sem instalar nada.
   
   **NÃO são incluídos** arquivos do editor:
   `ConfiguracionProyecto.json`, `imgui.ini` nem a estrutura
   `FunshiEngine-DATA/Proyects/`.

O diálogo mostra um **indicador indeterminado** (barra de progresso falsa)
enquanto a compilação roda; o processo não bloqueia o editor. Enquanto a
exportação está em andamento, o diálogo **não pode ser fechado** (nem com o X
nem com Fechar); ao terminar ele fica aberto mostrando o resultado até que o
usuário o feche.

**O que se vê em cada momento:**

- **Configuração**: o formulário e, se a tentativa anterior não chegou a
  exportar, o motivo em vermelho (por exemplo, que não há projeto ou que a pasta
  dele não existe).
- **Exportando**: o indicador, a barra de progresso, a etapa em andamento
  (compilando, empacotando...) e a última linha do registro.
- **Resultado**: a mensagem final da exportação (a pasta onde ficou
  empacotado, ou o motivo da falha), com os botões **Fechar** e **Exportar
  novamente** (este último volta ao formulário com a mesma configuração).

> Se o diálogo mostrar «Projeto: (nenhum)», não há nenhum projeto ativo a
> partir do qual exportar: escolha ou abra um projeto antes de exportar.

**Rastro da exportação:** cada exportação deixa o seu próprio arquivo de log na
pasta `logs/` do motor (`FunshiEngine-DATA/logs/Exportacion_<AAAAMMDD_HHMMSS>.log`,
timestamp em UTC). Ali fica **tudo o que foi impresso no terminal durante a
compilação** (o configure do CMake, o progresso da compilação, os avisos do
compilador e do linker) junto com o registro da exportação. A mensagem final do
diálogo informa o caminho exato do arquivo, e as etapas são acrescentadas ao
final umas das outras (o configure não apaga o que a compilação escreveu). É o
lugar para olhar quando a exportação falha ou quando o compilador avisa algo.

> A compilação acontece em um diretório próprio, na pasta temporária do
> sistema: duas exportações simultâneas não se atrapalham (cada uma compila no
> seu) e ali não ficam restos das exportações que falharam.

> Os scripts C++ do projeto vão como fontes e são compilados na **primeira
> execução** do jogo na máquina que o roda: é preciso um compilador C++ lá
> (`g++`/`cl` no PATH ou a variável `FUNSHI_CXX`). As execuções seguintes
> reutilizam o artefato já compilado.

**Requisitos para a compilação cruzada para Windows:** toolchain MinGW
(`x86_64-w64-mingw32-g++`, `x86_64-w64-mingw32-gcc`, `windres`) e as
dependências do motor compiladas para MinGW (GLFW, Bullet, Assimp).

**Iniciar o jogo exportado:**
```bash
# Linux
./FunshiEngine-DATA/Exportaciones/MiJuego/MiJuego

# Windows
FunshiEngine-DATA\Exportaciones\MiJuego\MiJuego.exe
```

> O binário exportado inicia direto no modo jogo (clique duplo, sem
> argumentos). É um executável standalone, **não é o editor**: não aceita
> `--proyecto` nem tem a estrutura do editor.

---

## 12. Aparência e configurações do editor

A vista **Opções** do menu inicial tem no alto a caixa **Geral** com o idioma
(Español, English, Português, Русский, Deutsch ou 日本語; muda os textos na hora e
é lembrado ao abrir o editor de novo) e embaixo cinco abas: Áudio, Aparência,
Controles, Atalhos e Projetos. Cada aba é uma caixa:

- **Áudio:** *Volume principal* (0.0 mudo, 1.0 máximo): afeta todos os efeitos
  sonoros da cena (`AudioSource`). Aplica-se na hora e é mantido ao fechar o
  editor.
- **Aparência:**
  - *Tema claro da interface* — começa no **escuro**.
  - *Modo preto e branco (interface e viewport)* — dessatura a interface
    inteira e força o fundo do viewport e a cor da grade para **branco com o
    tema claro ou preto com o escuro**: nesse modo a cor de fundo e a da grade
    escolhidas são ignoradas, e com o fundo branco a grade fica preta (e
    vice-versa), para que sempre seja visível.
  - *Cor de destaque da interface* — só RGB: a transparência de cada elemento é
    definida pelo tema, não pela cor escolhida.
  - *Cor da parte superior do céu* — cor do degradê na zona alta do viewport
    (por padrão cinza-escuro).
  - *Cor da parte inferior do céu* — cor do degradê na zona baixa do viewport
    (por padrão cinza-escuro).
  - *Raio de esmaecimento* (20 a 600 unidades): raio do círculo-horizonte do
    chão; a grade é desenhada até ali e esmaece em direção à borda.
  - *Restaurar aparência* — volta o perfil completo aos valores de fábrica
    (tema escuro, sem modo preto e branco, destaque azul, céu cinza-escuro).
  - *Escala da interface* — *Automática* (padrão) usa a escala que o sistema
    informa para o monitor da janela; também pode ser fixada de 75 % a 200 %.
    Aumenta ou reduz ao mesmo tempo letras, espaçamentos, botões e painéis,
    para que a interface não fique espremida em telas de alta densidade nem
    gigante nas pequenas. Aplica-se na hora, acompanha o monitor se a janela
    for movida para outro e é lembrada ao abrir o editor de novo. O reset geral
    a volta para *Automática*.
- **Controles:** *Sensibilidade da câmera*
  (mouse look, 0.02 a 5.0) e *Sensibilidade de movimento* (velocidade de
  `WASD`, 0.1 a 5.0).

Além disso, há um botão **Restaurar configurações** (embaixo, ao lado de
**Voltar**, fora das abas) que volta **todas** as configurações aos padrões,
mantendo o nome do projeto. Antes de aplicar, pede confirmação.

*Raio de esmaecimento* é o raio do círculo-horizonte do chão, em unidades do
mundo: a grade é desenhada até ali e esmaece em direção à borda, e a guia de
eixo some nesse mesmo círculo. Com um raio curto o chão chega menos longe e são
desenhadas menos linhas (mais fluido); com um longo chega mais longe e custa
mais. A grade só é refeita quando muda algo que a afeta (câmera, raio ou cor):
com a câmera parada, editar a cena não custa geometria nova, embora convenha
não passar do raio necessário. O trecho completamente opaco é sempre a mesma
fração do raio (40 de cada 150), então ao aumentá-lo o degradê cresce junto, em
vez de se esticar. O valor padrão é 150 e *Restaurar aparência* o volta para lá.

O editor usa a fonte **Noto Sans** (com Noto Sans JP para o japonês), então os
textos com acentos, cirílico ou kana/kanji aparecem sem caixas vazias. Se a
pasta `Fuentes/` faltar na instalação, o editor inicia do mesmo jeito com a
fonte interna do Dear ImGui.

As mudanças se aplicam **ao vivo**, sem reiniciar: o destaque chega a **todos**
os papéis da interface (botões, abas do dock, campos de entrada, sliders,
checkboxes, links, bordas, separadores e tabelas) e os cinzas azulados de
fábrica ficam em cinza neutro, então ao mudar de cor não sobram restos do azul
clássico.

- O **céu** é renderizado como um degradê entre *Cor da parte superior do céu*
  e *Cor da parte inferior do céu*. As duas cores são salvas exatamente como o
  usuário as escolhe —um céu claro é uma escolha válida— e o degradê as mistura.
  No modo preto e branco as duas partes são forçadas a branco (tema claro) ou
  preto (tema escuro). O degradê é desenhado como primeira passada do viewport,
  com o teste de profundidade ativo mas sem escrever nele, então fica atrás da
  grade e dos objetos. Se um objeto tiver o componente **Skybox** visível com as
  seis faces atribuídas, o cubemap dele substitui o degradê (veja "Skybox
  (cubemap de seis faces)" na seção 4).

- A cor do céu depende de **para onde a câmera olha**, não da posição do pixel
  na tela: o shader desprojeta cada pixel para o plano distante e usa a
  componente vertical desse raio de visão. Por isso o céu acompanha a câmera em
  vez de ficar pregado na tela como um papel de parede. Na prática:

  - Olhando para o **zênite** vê-se a cor superior; olhando para o **chão**, a
    inferior.
  - No **horizonte** fica a faixa de mistura, e as cores puras aparecem a uns
    20 graus acima e abaixo dele.
  - **Girar** a câmera de um lado para o outro percorre o degradê do mesmo modo
    que olhar para cima ou para baixo; **se deslocar** (translação) não o muda,
    porque a direção de visão é a mesma.

- Persistência: a **aparência**, o idioma e as duas sensibilidades são salvos na
  configuração geral, na raiz de dados do motor
  (`FunshiEngine-DATA/Configuraciones/Configuracion.json` —junto ao binário se o
  motor puder escrever ali, ou na pasta de dados do usuário se não (veja "Onde
  ficam os dados" na seção 2)—). O **gizmo** (operação e sistema de
  coordenadas), a **janela de câmeras**, a **visibilidade das janelas** e a
  **câmera ativa** são salvos por projeto, em
  `Proyects/<projeto>/Memory/ConfiguracionProyecto.json`. A escrita é
  **atômica** (arquivo temporário + rename: uma queda de energia não deixa o JSON
  cortado) e a configuração geral é salva de forma **adiada**: enquanto você
  muda opções ao vivo ela é escrita no máximo uma vez a cada 250 ms, e sempre ao
  sair ou com Ctrl+S. Tolera arquivos ausentes ou corrompidos.

---

## 13. Scripts: conceitos e ciclo de vida

Os comportamentos do jogo são escritos como **scripts dinâmicos**: arquivos
`.cpp` ou `.java` dentro do projeto que o editor compila a quente e executa
durante a Depuração e o Jogo.

- São criados no explorador: clique direito sobre a pasta atual > "Novo script"
  e, no diálogo que se abre, escolha **C++ (`.cpp`)** ou **Java (`.java`)**
  (este último disponível se o motor foi compilado com suporte a JNI).
- **O nome do arquivo deve ser `<ClassName>.cpp`** (a classe == nome do
  arquivo). O backend compila a classe como `FUNSHI_<ClassName>` por meio de
  `-DFUNSHI_NOMBRE_CLASE=<ClassName>`.
- Ciclo de vida em C++ (`IScriptBehaviour`): `onStart(owner)` ao entrar em
  Depuração ou Jogo, `onUpdate(owner, deltaTime)` a cada frame de simulação, e
  `onStop(owner)` opcional ao terminar.
- **SerializeField:** os campos declarados com as macros `REFLECT_*` aparecem
  editáveis no inspetor, são salvos com a cena e sobrevivem ao hot reload (são
  reinjetados pelo nome do campo).
- Um GameObject pode ter vários componentes **Script**. Cada componente mantém
  a sua própria fonte, campos refletidos e estado; todos aparecem no inspetor e
  participam separadamente do ciclo de vida da simulação.
- No menu de contexto do cabeçalho de cada componente Script é possível mudar o
  nome dele; ele fica salvo e organiza os painéis sem alterar o nome da classe
  do arquivo fonte. Os campos SerializeField aparecem dentro do mesmo painel,
  abaixo da fonte, e os seus nomes e tipos continuam disponíveis depois de
  recarregar a cena.
- Os ângulos de rotação da API de scripts usam radianos, embora o componente
  `Transform` os guarde internamente em graus.
- Hot reload pelo mtime da fonte: durante a simulação, salvar o `.cpp`/`.java`
  recompila e recarrega o comportamento mantendo os valores.
- A aba **Registro** do **Console** mostra o toolchain (compilador C++, javac,
  libjvm, cache) e o resultado da compilação/carga de cada script da cena.
- Os erros de carga/compilação são informados na aba **Registro** do **Console** e
  no log do motor (`logs/FunshiEngineGL_*.log` na pasta de dados, seção 2); o
  painel do componente não os repete: ele fica com a fonte atribuída e os seus
  SerializeField.

### Tarefas em segundo plano

Um cálculo longo (procurar um caminho, gerar um mapa, ler um arquivo grande)
não precisa travar o jogo. O script o envia para outra thread e recebe o
resultado na thread principal:

```cpp
enSegundoPlano([this] { ruta = buscarCamino(destino); },  // outra thread
               [this] { seguir(ruta); });                  // thread principal
despues(2.0f, [this] { abrirPuerta(); });   // após 2 s de jogo (a pausa não conta)
```

- O trabalho não usa `api` nem `servicios`: fora da thread principal eles não
  fazem nada e deixam um aviso no log. Leia os dados antes, calcule e aplique o
  resultado na segunda função.
- `enHiloPrincipal(f)` executa `f` antes do próximo `onUpdate` e pode ser
  chamada de um trabalho. `cancelarTarea(id)` cancela; dentro de um trabalho
  longo, `tareaCancelada()` diz se convém parar. `esHiloPrincipal()` diz em
  qual thread se está.
- Tudo o que foi pedido pertence ao script: é cancelado sozinho ao parar,
  recarregar o script ou mudar de cena.
- Java: `Nativo.tareaEnSegundoPlano(trabajo, alTerminar)`,
  `Nativo.tareaDespues(segundos, f)` etc. Kotlin: `Tareas.enSegundoPlano({ ... }) { r -> ... }`.
  Rust: `ctx.tareas().en_segundo_plano(...)`.

### Partidas em rede

Um jogador abre a partida (servidor) e os outros se conectam. As mensagens
levam um tipo (um nome) e dados montados com `EscritorMensaje`; são lidas com
`LectorMensaje` na mesma ordem.

```cpp
void onStart(GameObject*) override {
    red().alConectarJugador([](int jugador) { /* alguém entrou */ });
    red().alRecibir("disparo", [this](int jugador, MotorScript::LectorMensaje& m) {
        float x = m.real();
        float z = m.real();
        disparar(jugador, x, z);
    });
    red().iniciarServidor(7777);              // ou red().conectar("192.168.0.10", 7777)
}
// ...
red().enviarATodos("disparo",
                   MotorScript::EscritorMensaje().real(x).real(z),
                   MotorScript::CanalRed::EnOrden);
```

- `iniciarServidor(puerto, maxJugadores, clave, idJuego, dedicado)`: com
  `clave` só entra quem a conhece; `idJuego` diferente de 0 deixa outros jogos
  de fora; `dedicado` faz o servidor não jogar. `conectar(direccion, puerto,
  clave, datosEntrada)` aceita um IP ou um nome; `datosEntrada` chega ao
  servidor, que decide em `alPedirEntrada`. `desconectar()` fecha.
- Canais: `NoConfiable` (pode se perder; para posições enviadas com
  frequência, até 1100 bytes), `Confiable` (sempre chega) e `EnOrden` (sempre
  chega, em ordem).
- `enviar(jugador, ...)` envia a um; `enviarATodos` envia do servidor a todos,
  ou do cliente ao servidor. O servidor é o jogador 0.
- Avisos: `alConectarJugador`, `alDesconectarJugador(jugador, motivo)`,
  `alConectarse`, `alFallarConexion(motivo)`, `alPerderConexion(motivo)`,
  `alPedirEntrada(jugador, texto)` e `alEscenaListaEnTodos(escena)`. Cada um
  devolve um id para `quitarOyente`. Os ouvintes pertencem ao script e são
  removidos ao pará-lo ou recarregá-lo.
- A partida continua ao mudar de cena e durante a pausa (as mensagens que
  chegam em pausa esperam o jogo continuar). Ela fecha ao parar o jogo.
- `miId()`, `jugadores()`, `ping(jugador)`, `perdida(jugador)` e
  `ultimoMotivo()` dão o estado da partida.
- As funções de rede anteriores da tabela `servicios` (`redIniciarHost`,
  `redConectar`, `redEnviar`, `redRecibir`...) continuam funcionando.
- Java e Kotlin usam a classe `Red`: `Red.iniciarServidor(7777)`,
  `Red.alRecibir("disparo", (jugador, m) -> { float x = m.real(); })`.
  Rust: `ctx.red()` com `Escritor` e `Lector`.
- O que viaja são mensagens: cada script decide quais objetos atualiza com
  elas. Os objetos não são copiados sozinhos de uma máquina para outra.

### Cenas e dados da partida

Um projeto pode ter várias cenas. A partir dos scripts:

```cpp
escenas().cargar("Nivel 2");      // por nome ou id, ao terminar o frame
escenas().cargarIndice(1);        // pela posição na lista do projeto
escenas().recargar();             // a mesma cena desde o início

escenas().alCargarEscena([this](const std::string& escena, const std::string& anterior) {
    // a cena nova está aberta e todos os seus scripts passaram por onStart
});
escenas().alDescargarEscena([this](const std::string& escena, const std::string& siguiente) {
    partida().fijar("vidas", vidas);  // antes de os scripts pararem
});
```

- Só vale o primeiro pedido de troca de cada frame. `actual()`, `actualId()`,
  `actualIndice()`, `cantidad()`, `nombre(i)` e `existe(nombre)` dão a lista de
  cenas. Ao entrar em Play, `alCargarEscena` chega com `anterior` vazio.
- A música de fundo continua tocando ao trocar de cena se a cena nova não
  trouxer outra. Se ela tiver seu próprio componente Música, toca essa.
- **Dados da partida:** `partida()` guarda valores com nome (número, texto,
  sim/não ou JSON) que passam de uma cena para outra e sobrevivem às recargas
  de scripts. São apagados ao parar o jogo.

```cpp
partida().fijar("vidas", 3);
partida().fijarJson("inventario", R"({"llaves":2})");
int vidas = static_cast<int>(partida().numero("vidas", 3));
partida().guardar("partidas/ranura1.json");   // relativo à pasta do jogo
partida().cargar("partidas/ranura1.json");    // se falhar, nada muda
```

- **Em rede:** o servidor chama `red().cambiarEscenaParaTodos("Nivel 2")`.
  Todos carregam a cena e, quando todos estão prontos, o servidor recebe
  `alEscenaListaEnTodos`. Enquanto uma cena carrega, as mensagens que chegam
  esperam os scripts da cena nova, então não se perdem. Quem entra tarde vai
  direto para a cena da partida.
- Java: classes `Escena` e `Partida` (`Escena.alCargar((escena, anterior) -> { })`,
  `Partida.fijar("vidas", 3)`). Kotlin: `Escenas.alCargarEscena { escena, anterior -> }`
  e `Partida`. Rust: `ctx.escenas().al_cargar_escena(...)` e `ctx.partida()`.

---

## 14. Scripts em C++: referência completa

### 13.1 Modelo (idêntico ao que o editor gera)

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

### 13.2 Campos SerializeField (macros REFLECT_*)

Declare-os entre `REFLECT_INICIO(<Classe>)` e `REFLECT_FIN` (podem ficar na
área `public` ou `private`; a macro abre `public`). Tipos suportados:

| Macro | Tipo do campo | Exemplo |
|---|---|---|
| `REFLECT_CAMPO(nombre)` | `int`, `float`, `double`, `bool`, `std::string`, `vec3` | `int vidas = 3;` |
| `REFLECT_CAMPO(objetivo)` | `GameObject*` | referência atribuída arrastando um objeto da hierarquia |
| `REFLECT_COMPONENTE(hud, "InterfaceComponent")` | `T*` de um componente | referência a um componente de outro objeto; é atribuída arrastando o componente do inspetor dele. O tipo é escrito como texto (`"InterfaceComponent"` para a interface web ou `"Canvas"` para a nativa) |
| `REFLECT_ARRAY(puntos)` | `std::vector<T>` de primitivos / `vec3` / `std::vector<GameObject*>` | `std::vector<float> ratios;` |
| `REFLECT_GRUPO(misil)` | struct aninhada com o seu próprio bloco `REFLECT_*` | `Misil misil;` |
| `REFLECT_GRUPOS(oleadas)` | `std::vector<S>` de structs refletidas | `std::vector<Oleada> oleadas;` |

Exemplo com todos os casos:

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

Notas:
- As referências `GameObject*` são atribuídas arrastando um objeto da
  hierarquia sobre o campo do inspetor. São serializadas pelo **nome** do objeto
  (não pelo ponteiro), sobrevivem ao hot reload e podem ser limpas com `x`.
- Para atribuir uma câmera, arraste o objeto que contém o seu componente
  `CameraComponent`; o campo recebe o `GameObject*` desse objeto.
- O editor mostra cada campo com o seu widget (InputFloat, Checkbox,
  InputText, ColorEdit para `vec3` quando se aplica e destino de arrastar e
  soltar para referências).
- Se o inspetor mostrar "Sem campos SerializeField", verifique se o bloco
  `REFLECT_*` está dentro da classe e se `camposReflejados()` devolve
  `reflexion()`.

### 13.3 Acesso ao GameObject: tabela `api`

O motor injeta em cada instância a tabela `MotorScript::ApiScriptGameObject`
(via `conectarApi`, que o backend chama ao criar o comportamento). Os scripts a
usam como `this->api->...` e **devem verificar `if (api)`** antes de usá-la.

**Versionamento APPEND-ONLY:** os membros novos são sempre adicionados ao final
da struct, sem reordenar nem mudar tipos. O campo `version` (no final) permite
guardas:
`if (api->version >= 2) { float y = api->rotacionEjeY(owner); }`.
Não se promete compatibilidade binária entre versões do motor: ao mudar a API
ou o runtime, o cache invalida os artefatos e recompila os scripts contra a
versão atual.

| Função | Versão | Assinatura | Descrição |
|---|---|---|---|
| `api->nombre(owner)` | 1 | `const char* (const void*)` | nome do objeto |
| `api->posicionX/Y/Z(owner)` | 1 | `float (const void*)` | posição local por eixo |
| `api->fijarPosicion(owner,x,y,z)` | 1 | `void (void*, float, float, float)` | define a posição local |
| `api->fijarEscala(owner,x,y,z)` | 1 | `void (void*, float, float, float)` | define a escala |
| `api->fijarRotacionEjes(owner,ang,x,y,z)` | 1 | `void (void*, float, float, float, float)` | gira `ang` rad em torno do eixo `(x,y,z)` |
| `api->imprimirConsola("texto")` | 1 | `void (const char*)` | log no console do editor |
| `api->rotacionAngulo(owner)` | 2 | `float (const void*)` | ângulo de rotação (radianos) |
| `api->rotacionEjeX/Y/Z(owner)` | 2 | `float (const void*)` | eixo de rotação por componente |
| `api->escalaX/Y/Z(owner)` | 2 | `float (const void*)` | escala por eixo |
| `api->fijarVelocidadHorizontal(owner,x,z)` | 3 | `bool (void*, float, float)` | define a velocidade horizontal mundial do `RigidBody`; `false` se não houver corpo |
| `api->saltar(owner,velocidad)` | 3 | `bool (void*, float)` | pula com o `RigidBody` se estiver apoiado; `false` se estiver no ar ou não houver corpo |
| `api->etiqueta(owner)` | 4 | `const char* (const void*)` | devolve o tag do objeto |
| `api->tieneEtiqueta(owner,tag)` | 4 | `bool (const void*, const char*)` | compara o tag do objeto |
| `api->objetoDeCollider(collider)` | 4 | `void* (const void*)` | devolve o GameObject dono do colisor; `nullptr` se não tiver dono |
| `api->masa(owner)` | 5 | `float (const void*)` | massa do `RigidBody`; `0` se não houver corpo |
| `api->fijarMasa(owner,masa)` | 5 | `bool (void*, float)` | define a massa (`0` = estático); `false` se não houver corpo |
| `api->usaGravedad(owner)` | 5 | `bool (const void*)` | se o corpo responde à gravidade |
| `api->fijarUsoGravedad(owner,usar)` | 5 | `bool (void*, bool)` | liga ou desliga a gravidade por corpo; `false` se não houver corpo |
| `api->escalaGravedad(owner)` | 5 | `float (const void*)` | fator sobre a gravidade global; `0` se não houver corpo |
| `api->fijarEscalaGravedad(owner,escala)` | 5 | `bool (void*, float)` | define o fator (`1` = igual, `0` = flutua); `false` se não houver corpo ou não for finito |
| `api->friccion(owner)` | 5 | `float (const void*)` | fricção de contato; `0` se não houver corpo |
| `api->fijarFriccion(owner,friccion)` | 5 | `bool (void*, float)` | define a fricção (`0` = desliza); `false` se não houver corpo ou for negativa |
| `api->posicionCongelada(owner,eje)` | 5 | `bool (const void*, int)` | trava de posição no eixo (`0` = X, `1` = Y, `2` = Z) |
| `api->fijarFreezePosicion(owner,x,y,z)` | 5 | `bool (void*, bool, bool, bool)` | trava a posição por eixos; `false` se não houver corpo |
| `api->rotacionCongelada(owner,eje)` | 5 | `bool (const void*, int)` | trava de rotação no eixo |
| `api->fijarFreezeRotacion(owner,x,y,z)` | 5 | `bool (void*, bool, bool, bool)` | trava a rotação por eixos; `false` se não houver corpo |

Os tags são strings dinâmicas, não um `enum`: podem ser atribuídos no Inspetor
e o motor registra os valores usados para oferecê-los nos demais objetos. Os
objetos de cenas salvas mantêm o seu tag; as cenas anteriores a esse dado
carregam como `Untagged`.

Os scripts recebem as mudanças de contato em `onCollisionEnter`,
`onCollisionStay` e `onCollisionExit`, com o `GameObject` próprio, o colisor
próprio e o colisor oposto. O colisor oposto permite obter o dono com
`api->objetoDeCollider(otro)` e consultar o seu tag. Java tem os callbacks
equivalentes `colisionInicio`, `colisionPersistencia` e `colisionFin`; os seus
colisores são recebidos como handles `long`.

```cpp
void onCollisionEnter(GameObject*, Collider*, Collider* otro) override {
    if (!api || api->version < 4) return;
    void* objetoSuelo = api->objetoDeCollider(otro);
    if (api->tieneEtiqueta(objetoSuelo, "suelo"))
        sobreSuelo = true;
}
```

O plano de gravidade interno do Bullet não é um GameObject e não tem
`Collider` nem tag. Para detectar `"suelo"` pelos scripts, o chão deve ser um
objeto de cena com colisor e RigidBody estático (massa `0`), com o tag
`"suelo"`. O pulo também exige que o RigidBody do jogador esteja apoiado.

Exemplo de uso combinado:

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

### 13.4 Serviços da cena: tabela `servicios` (v9)

Além de `api`, `IScriptBehaviour` expõe `this->servicios`: acesso aos serviços
do motor que **não são do objeto**, mas da cena (áudio, busca de objetos e
teclado). A GameScene a injeta ao iniciar a simulação, antes do primeiro
`onStart`. Ao terminar a simulação, os serviços continuam disponíveis durante
`onStop`; depois, os sons iniciados pelos scripts e os `AudioSource` dos
componentes são parados, e a tabela é desconectada.
Fora da simulação as funções são no-ops tolerantes: devolvem
`false`/`nullptr`/`-1`, sem bloquear.
Mesma convenção APPEND-ONLY com `servicios->version` no final.

| Função | Assinatura | Descrição |
|---|---|---|
| `servicios->reproducirSonido(ruta, vol, loop)` | `int (const char*, float, bool)` | reproduz o arquivo de áudio do **caminho** (relativo a `src<projeto>/` ou absoluto); devolve um handle >= 0, ou -1 se o arquivo não existir |
| `servicios->detenerSonido(handle)` | `void (int)` | para a reprodução do handle |
| `servicios->objetoPorNombre("Enemigo")` | `void* (const char*)` | busca um GameObject pelo nome na cena; `nullptr` se não existir. O ponteiro vale enquanto o objeto viver |
| `servicios->objetoPorId(7)` (v3) | `void* (int)` | busca um GameObject pelo id da cena; `nullptr` se não existir |
| `servicios->objetoPorEtiqueta("suelo")` (v3) | `void* (const char*)` | busca o primeiro GameObject com esse tag; `nullptr` se nenhum o tiver. Útil para referências opcionais (ex.: a câmera de um controlador) |
| `servicios->teclaSostiene("W")` | `bool (const char*)` | tecla mantida pressionada |
| `servicios->teclaPresionada("SPACE")` | `bool (const char*)` | tecla pressionada neste frame (borda de pressão) |
| `servicios->teclaSoltada("F")` | `bool (const char*)` | tecla solta neste frame (borda de soltura) |
| `servicios->deltaMouseX()` | `float ()` | movimento horizontal do mouse em pixels no frame atual |
| `servicios->deltaMouseY()` | `float ()` | movimento vertical do mouse em pixels no frame atual |
| `servicios->fijarGravedadGlobal(x,y,z)` (v4) | `void (float, float, float)` | define a gravidade do mundo físico; cada corpo a recebe pela sua escala |
| `servicios->gravedadGlobalX/Y/Z()` (v4) | `float ()` | gravidade global por eixo |
| `servicios->crearObjeto("Enemigo",padre)` (v4) | `void* (const char*, void*)` | cria um objeto vazio como filho de `padre` (`nullptr` = raiz). Devolve o ponteiro na hora para configurá-lo, mas ele entra na cena no fim do frame; vale enquanto o objeto viver |
| `servicios->destruirObjeto(obj)` (v4) | `bool (void*)` | marca para excluir no fim do frame (seguro até sobre si mesmo); `false` se não existir |
| `servicios->clonarObjeto(orig,padre)` (v4) | `void* (const void*, void*)` | cópia profunda (componentes incluídos) como filha de `padre`; mesma validade adiada de criar. Os scripts copiados compilam sob demanda |
| `servicios->agregarColliderEsfera(obj,radio)` (v4) | `bool (void*, float)` | adiciona colisor esfera; `false` se já tiver um ou o raio não for válido |
| `servicios->agregarColliderCubo(obj,radio)` (v4) | `bool (void*, float)` | adiciona colisor cubo; mesmas condições |
| `servicios->agregarRigidBody(obj,masa)` (v4) | `bool (void*, float)` | adiciona corpo com massa; `false` se não houver colisor ou já tiver corpo |
| `servicios->instanciarPrefab("Enemigo",padre)` (v5) | `void* (const char*, void*)` | instancia um prefab pelo nome como filho de `padre` (`nullptr` = raiz). Devolve a raiz da instância (válida no fim do frame). |
| `servicios->listarPrefabs()` (v5) | `const char** ()` | lista os nomes dos prefabs disponíveis; array terminado em `nullptr`. |
| `servicios->interfazDeObjeto("HUD")` (v6) | `void* (const char*)` | handle da interface web (HUD) do objeto com esse nome, ou `nullptr` se não existir ou não tiver `InterfaceComponent`. O handle é opaco: identifica o componente |
| `servicios->interfazActiva(iface)` (v6) | `bool (const void*)` | estado de visibilidade da interface |
| `servicios->interfazEstablecerActiva(iface,activa)` (v6) | `void (void*, bool)` | mostra/oculta a interface |
| `servicios->interfazEstablecerEstado(iface,json)` (v6) | `bool (void*, const char*)` | substitui a árvore de estado que o motor entrega à interface; `false` se o texto não for um objeto JSON válido |
| `servicios->interfazEstablecerValor(iface,ruta,valorJson)` (v6) | `bool (void*, const char*, const char*)` | define um valor no caminho (JSON Pointer, p. ex. `"/jugador/vida"`; aceita-se sem a barra inicial), criando os objetos intermediários; `valorJson` é um literal JSON de qualquer tipo |
| `servicios->interfazValor(iface,ruta)` (v6) | `const char* (void*, const char*)` | valor que a interface devolveu ao motor nesse caminho, como texto JSON, ou `nullptr` se não existir |
| `servicios->reproducirMusica(ruta,vol,fundido)` (v8) | `bool (const char*, float, float)` | reproduz uma faixa de música pelo **caminho** (relativo a `src<projeto>/` ou absoluto); `false` se o arquivo não existir. Se a faixa não estiver na lista do componente `Musica`, toca sozinha |
| `servicios->detenerMusica(fundido)` (v8) | `void (float)` | para a música (com fade-out opcional) |
| `servicios->volumenMusica(vol)` (v8) | `void (float)` | volume do bus de música (todas as faixas juntas, de 0 a 1) |
| `servicios->interfazNativaDeObjeto(nombre)` (v9) | `void* (const char*)` | handle da interface **nativa** (HUD que o motor desenha) do objeto com esse nome, ou `nullptr` se não existir ou não estiver dentro de um `Canvas`. O handle é opaco: identifica o objeto do Canvas |
| `servicios->interfazNativaVisible(iface)` (v9) | `bool (const void*)` | se a interface nativa está ativa (visível) |
| `servicios->interfazNativaEstablecerVisible(iface,visible)` (v9) | `void (void*, bool)` | mostra ou oculta a interface nativa |
| `servicios->interfazNativaEstablecerTexto(iface,id,texto)` (v9) | `bool (void*, const char*, const char*)` | muda o texto do widget com esse identificador; `false` se nenhum widget tiver esse identificador |
| `servicios->interfazNativaEstablecerVisibleWidget(iface,id,visible)` (v9) | `bool (void*, const char*, bool)` | mostra ou oculta um widget; `false` se nenhum widget tiver esse identificador |
| `servicios->interfazNativaBotonPulsado(iface,id)` (v9) | `bool (void*, const char*)` | se esse botão recebeu o clique no frame atual (borda de pressão) |
| `servicios->fijarEfectoPantalla(ruta,intensidad,segundos)` (v28) | `bool (const char*, float, float)` | caminho de um `.frag`/`.glsl` do projeto, intensidade 0..1 e segundos para chegar (0 = de uma vez); `false` se não houver simulação ou o caminho não for um shader (seção 22) |
| `servicios->efectoPantalla(ruta)` (v28) | `float (const char*)` | intensidade atual do efeito (0 se estiver desligado) |
| `servicios->fijarParametroEfectoPantalla(ruta,indice,valor)` (v28) | `bool (const char*, int, float)` | define `uParametros[indice]` (0 a 3) do efeito; é guardado mesmo que o efeito ainda não esteja ligado |
| `servicios->quitarEfectosPantalla()` (v28) | `void ()` | desliga todos os efeitos dos scripts |
| `servicios->raycastCapas(ox,oy,oz,dx,dy,dz,alcance,mascara,...)` (v29) | `bool (float×7, unsigned, float*×7, void**)` | como `raycast`, mas só contra as camadas da máscara (bit 0 = camada 0) |
| `servicios->mascaraDeCapa(nombre)` (v29) | `unsigned (const char*)` | bit da camada com esse nome (0 se não existir) |
| `servicios->cuerpoDormido(objeto)` / `despertarCuerpo(objeto)` (v29) | `bool (const void*)` / `bool (void*)` | se o RigidBody está em repouso / acorda-o (`false` sem RigidBody) |
| `servicios->calidadPerfil()` / `calidadFijarPerfil(perfil)` (v29) | `const char* ()` / `bool (const char*)` | perfil de qualidade atual (`"bajo"`, `"medio"`, `"alto"`, `"personalizado"`) / aplica um só em memória |

Os deltas do mouse se acumulam durante o frame e são zerados ao avançar para o
seguinte. São capturados no Jogo e quando o cursor está travado durante a
Depuração; a primeira posição após iniciar a simulação só define a origem e não
produz um salto.

As teclas usam os nomes de tecla do GLFW sem o prefixo `GLFW_KEY_`:
`"A"`..`"Z"`, `"D0"`..`"D9"`, `"F1"`..`"F12"`, `"SPACE"`, `"ENTER"`, `"TAB"`,
`"ESCAPE"`, `"LEFT_SHIFT"`, `"RIGHT_SHIFT"`, `"LEFT_CONTROL"`, `"UP"`,
`"DOWN"`, `"LEFT"`, `"RIGHT"`, entre outras. As letras são maiúsculas.

Exemplo: controle por teclado + som + busca de objetos:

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

> **Notas de modularidade:** a tabela `servicios` é diferente de `api` de
> propósito: áudio/busca/teclado são serviços da cena, não do objeto, e são
> injetados como ponteiros opacos (`AudioEngine*`, `SceneRegistry*`,
> `InputScripts*`) que o módulo de scripts envolve sem conhecer os seus
> cabeçalhos. Java usa as funções estáticas equivalentes de `Nativo`, descritas
> na seção 15.

### 13.5 Notas do backend C++

- A fonte é compilada para `.so` (Linux), `.dll` (Windows) ou `.dylib` (macOS).
  O conjunto de flags é decidido pela **família do compilador**, não pelo
  sistema operacional: o MSVC (`cl.exe`) recebe
  `/nologo /LD /std:c++17 /O2 /MD /EHsc` e o GCC/Clang (`g++`, `c++`, `clang++`,
  incluindo MinGW no Windows) recebe `-std=c++17 -shared -fPIC -O2`; nos dois
  casos é adicionado `-DFUNSHI_NOMBRE_CLASE=<ClassName>`.
- **Runtime de C++ compartilhado (Windows/MSVC):** a `.dll` do script é
  compilada com o **mesmo CRT dinâmico do engine** (`/MD` em Release, `/MDd` em
  Debug) e com `/EHsc`. Não é uma preferência de estilo: os `SerializeField`
  cruzam a fronteira da `.dll` com `std::string`, `std::vector` e
  `std::function`, então a memória é alocada em um módulo e liberada no outro.
  Compilar o script com o CRT estático (`/MT`) dá à `.dll` o seu próprio heap, e
  liberar memória do outro lado corrompe o heap: o motor morre ao atribuir o
  script, sem log nem backtrace. O runtime do engine é declarado no
  `CMakeLists.txt` (`CMAKE_MSVC_RUNTIME_LIBRARY`) e chega ao script como
  `FUNSHI_CXX_RUNTIME_FLAG`; o cache de artefatos inclui esse contrato e a
  versão do runtime de scripts, então mudar os flags ou a API recompila os
  binários sozinho (não é preciso apagar `%TEMP%/funshi_scripts` à mão).
- O `.so` do script **não é vinculado ao motor**: todo o acesso passa pela
  tabela `api` de ponteiros de função. Não inclua cabeçalhos do motor além de
  `IScriptBehaviour.h`; em particular evite arrastar Bullet/Assimp (opcional:
  use `<cmath>`, `<string>`, `<vector>` e o resto da STL).
- A classe compilada se chama `FUNSHI_<ClassName>`: o mesmo template
  (`FUNSHI_NOMBRE_CLASE`) compila para qualquer `<ClassName>.cpp`.
- O cache de artefatos compilados e o caminho do compilador aparecem na janela
  Estado.
- **Windows:** o motor invoca o `cl.exe` através do `vcvars64.bat` do mesmo
  toolset MSVC, porque o `cl.exe` resolve os cabeçalhos do CRT (incluindo
  `<cstddef>`) e as bibliotecas por `INCLUDE`/`LIB`. Com isso o editor funciona
  igual se for iniciado pelo Explorador ou pelo Visual Studio. O toolset é
  procurado nesta ordem: o que se deduz do caminho do compilador (um build de
  desenvolvimento, onde esse caminho é desta máquina) e, se não houver nenhum,
  o que o usuário tiver instalado nas pastas do Visual Studio, de modo que o
  pacote instalado compila scripts C++ sem mexer em nada. Com o Visual Studio
  presente usa-se `cl` simplesmente (o próprio ambiente resolve o nome), de modo
  que o motor não fica preso à versão instalada. Se o compilador configurado
  for MinGW/g++ (`FUNSHI_CXX`, ou o embutido pelo build), são emitidos os flags
  do GCC: esse caminho também funciona e não precisa do `cl.exe` no ambiente. Os
  scripts Java não têm esse requisito (o javac é invocado pelo caminho
  absoluto).
- **Qual compilador é usado:** primeiro a variável de ambiente `FUNSHI_CXX`, se
  existir, que sempre manda; depois o compilador com que este motor foi
  compilado, mas só se esse caminho existir nesta máquina (no pacote instalado
  não existe, porque é o da máquina que o publicou); senão, `cl` no Windows com
  Visual Studio instalado ou `g++` no Linux, no macOS e no Windows com MinGW. O
  caminho final aparece na aba Registro do Console. Se `FUNSHI_CXX` apontar para algo que
  não existe, o motor avisa no log e o usa assim mesmo.
- **Export da fábrica no Windows/MSVC:** a função `FUNSHI_CREAR_COMPORTAMIENTO`
  precisa ser declarada com `FUNSHI_COMPORTAMIENTO_EXPORT` (é assim que o editor
  a gera). No MSVC um `extern "C"` puro **não é exportado sozinho**: a `.dll`
  compila, mas `GetProcAddress` não a encontra. Para os scripts escritos com o
  template antigo (sem a macro), o motor pede o export também no link
  (`/EXPORT:`), então eles continuam funcionando; as `.dll` compiladas antes
  dessa mudança simplesmente se recompilam sozinhas. No MinGW/Linux/macOS a
  macro fica vazia porque ali os símbolos são exportados por padrão.

---

## 15. Scripts em Java (JNI)

Requer que o motor tenha sido compilado com o JDK disponível
(`FUNSHI_JAVA=ON`); a aba Registro do Console mostra `javac`, `libjvm` e se o suporte
está ativo.

Em tempo de execução é preciso um **JDK** (não um JRE), porque o motor compila
o `.java` do projeto com `javac` antes de carregá-lo na JVM. O motor o procura
sozinho, nesta ordem:

1. `FUNSHI_LIBJVM` (caminho explícito para a biblioteca da JVM).
2. Um `jre/` ao lado do executável (reservado para empacotar um runtime).
3. `JAVA_HOME` (`<JAVA_HOME>/bin/server/jvm.dll` no Windows,
   `<JAVA_HOME>/lib/server/libjvm.so` no Linux e no macOS).
4. O caminho com que o binário foi compilado, que só existe se o jogo rodar na
   mesma máquina onde foi compilado.
5. As instalações típicas: o registro do Windows (`JavaSoft\JDK`,
   `JavaSoft\Java Development Kit`, `Eclipse Adoptium\JDK`) e as pastas
   `Program Files\{Java,Eclipse Adoptium,Microsoft,Amazon Corretto,Zulu}`, ou
   `/usr/lib/jvm` no Linux.

O `javac` é procurado na **mesma** raiz da JVM, então o `.java` é sempre
compilado com o mesmo JDK que depois o executa; isso importa porque um `javac`
de outra versão gera um `.class` que a JVM dele rejeita. Se essa raiz não tiver
`javac` (é um JRE), o motor **não** procura outro: os `.class` já compilados
continuam carregando e, ao compilar, ele avisa que é preciso um JDK, não um JRE.
Dá para forçar o compilador com a variável `JAVAC` (e a biblioteca da JVM com
`FUNSHI_LIBJVM`; se as duas forem definidas, a raiz de `FUNSHI_LIBJVM` é a que
manda no pareamento).

Quando uma classe não carrega, a mensagem diz **por quê**: a exceção que a JVM
lançou (`motivo:`), a pasta de cache, onde as classes foram procuradas e com
quais `javac` e `libjvm`. Com isso se distingue de relance entre "o `.java` não
compilou", "a classe não existe" e "o `.class` é de outra versão do Java".

O instalador do Windows (`FunshiEngineGL_setup.iss`) verifica se há um JDK
antes de instalar —exige `bin\server\jvm.dll` **e** `bin\javac.exe`, os dois, que
é o mesmo de que o motor precisa— e, se não o encontrar, oferece baixar e
instalar o Temurin JDK 17. O pacote do Linux (Qt IFW) não pode encadear
instaladores, então declara o requisito na descrição: na maioria das
distribuições o JDK já vem instalado.

### 15.1 Modelo gerado pelo editor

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

### 15.2 API do motor e serviços em Java

O Java tem acesso às mesmas operações de objeto e serviços de cena que o C++. O
objeto recebido como `long` é um handle opaco: é passado aos métodos que operam
sobre GameObject e não é interpretado nem modificado pelo script. As posições
consultadas ou definidas por `Nativo.posicionX/Y/Z` e `Nativo.fijarPosicion`
são **locais** ao transform do objeto.

| Operação | Métodos Java |
|---|---|
| Nome e transform local | `Nativo.nombre`, `posicionX/Y/Z`, `fijarPosicion`, `fijarEscala`, `fijarRotacion` |
| Getters de rotação e escala | `Nativo.rotacionAngulo`, `rotacionEjeX/Y/Z`, `escalaX/Y/Z` |
| Movimento com física | `Nativo.fijarVelocidadHorizontal`, `Nativo.saltar` |
| Propriedades físicas | `Nativo.masa`, `fijarMasa`, `usaGravedad`, `fijarUsoGravedad`, `escalaGravedad`, `fijarEscalaGravedad`, `friccion`, `fijarFriccion`, `posicionCongelada`, `fijarFreezePosicion`, `rotacionCongelada`, `fijarFreezeRotacion` |
| Tags e colliders | `Nativo.etiqueta`, `tieneEtiqueta`, `objetoDeCollider` |
| Contatos | `colisionInicio`, `colisionPersistencia`, `colisionFin` |
| Console | `Nativo.imprimir` |
| Áudio de script | `Nativo.reproducirSonido(ruta, volumen, bucle)`, `Nativo.detenerSonido(handle)` |
| Música | `Nativo.reproducirMusica(ruta, volumen, fundido)`, `Nativo.detenerMusica(fundido)`, `Nativo.volumenMusica(volumen)` |
| Busca de objetos | `Nativo.objetoPorNombre(nombre)`, `Nativo.objetoPorId(id)`, `Nativo.objetoPorEtiqueta(etiqueta)`; retornam `0` se não existir |
| Gravidade global | `Nativo.fijarGravedadGlobal(x, y, z)`, `Nativo.gravedadGlobalX/Y/Z` |
| Gestão de objetos | `Nativo.crearObjeto(nombre, padre)`, `Nativo.destruirObjeto(objeto)`, `Nativo.clonarObjeto(original, padre)`, `Nativo.agregarColliderEsfera/cubo(objeto, radio)`, `Nativo.agregarRigidBody(objeto, masa)` |
| Prefabs | `Nativo.instanciarPrefab(nombre, padre)`, `Nativo.listarPrefabs()` (retorna `String[]`) |
| Interfaces web (HUD) | `Nativo.interfazDeObjeto(nombre)` (handle opaco, `0` se não existir), `Nativo.interfazActiva(iface)`, `Nativo.interfazEstablecerActiva(iface, activa)`, `Nativo.interfazEstablecerEstado(iface, json)`, `Nativo.interfazEstablecerValor(iface, ruta, valorJson)`, `Nativo.interfazValor(iface, ruta)` (texto JSON ou `null`) |
| Interface nativa (HUD do motor) | `Nativo.interfazNativaDeObjeto(nombre)` (handle opaco, `0` se não existir), `Nativo.interfazNativaVisible(iface)`, `Nativo.interfazNativaEstablecerVisible(iface, visible)`, `Nativo.interfazNativaEstablecerTexto(iface, id, texto)`, `Nativo.interfazNativaEstablecerVisibleWidget(iface, id, visible)`, `Nativo.interfazNativaBotonPulsado(iface, id)` (`true` se esse botão foi clicado neste frame) |
| Efeitos de tela (v28) | `Nativo.fijarEfectoPantalla(ruta, intensidad, segundos)` (caminho do shader, intensidade e segundos; ver seção 22), `Nativo.efectoPantalla(ruta)`, `Nativo.fijarParametroEfectoPantalla(ruta, indice, valor)`, `Nativo.quitarEfectosPantalla()` |
| Camadas, repouso e qualidade (v29) | `Nativo.raycastCapas(ox, oy, oz, dx, dy, dz, alcance, mascara)` (distância ou `-1`), `Nativo.mascaraDeCapa(nombre)`, `Nativo.cuerpoDormido(objeto)`, `Nativo.despertarCuerpo(objeto)`, `Nativo.calidadPerfil()`, `Nativo.calidadFijarPerfil(perfil)`; passo fixo com `Eventos.alPasoFijo(s -> ...)` |
| Teclado | `Nativo.teclaSostiene`, `teclaPresionada`, `teclaSoltada` |
| Mouse | `Nativo.deltaMouseX`, `Nativo.deltaMouseY` (pixels por frame) |

O handle retornado por `objetoPorNombre`, `objetoPorId` ou `objetoPorEtiqueta`
pode ser passado aos getters e setters de `Nativo`. Um campo `public long` do
comportamento é uma referência a GameObject: no inspetor é atribuído por drag &
drop e no disco é salvo pelo nome, igual a `GameObject*` em C++. Os nomes de
teclas usam as mesmas strings GLFW do C++, incluindo os dígitos `D0`..`D9`. Os
serviços toleram não estar conectados; durante `detener` continuam conectados, e
os sons iniciados por scripts param ao terminar a simulação, sem parar os sons
próprios dos componentes antes de executar `detener`.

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

### 15.3 Diferenças em relação ao C++

- O ciclo é `iniciar` / `actualizar` / `detener`, e eles recebem o objeto como
  `long` (handle nativo), não como `GameObject*`.
- Os callbacks de contato recebem os handles do objeto e dos dois colliders;
  `Nativo.objetoDeCollider` resolve o dono do collider oposto.
- Os campos `public` do comportamento são SerializeField automáticos; não se
  usam macros.
- As operações do motor são chamadas como métodos estáticos de `Nativo`; em C++
  o acesso é pelas tabelas `api` e `servicios`.
- Cada carga usa um classloader novo (child-first: delega ao pai apenas
  `Nativo`, `Comportamiento` e classes do JDK), o que permite hot reload sem
  reiniciar a JVM.
- Úteis para prototipagem rápida; para desempenho, prefira C++.

---

## 16. Hot reload e depuração

- **C++:** salvar o `.cpp` durante a simulação recompila; o editor compara o
  mtime do fonte com o do artefato carregado. Os valores SerializeField são
  extraídos antes de descarregar e reinjetados pelo nome do campo ao terminar,
  de modo que reordenar campos no fonte não perde valores.
- **Vários objetos com o mesmo script:** se dois objetos apontam para o mesmo
  `.cpp` (ou o mesmo `.java`), ele é compilado uma só vez: o segundo componente
  usa o artefato que já está atualizado em vez de compilá-lo de novo, o que no
  Windows significaria reescrever uma `.dll` carregada (e o sistema recusa).
- **Java:** igual, com o classloader child-first; a JVM é reutilizada.
- **Aba Registro do Console:** para cada script mostra nome, ok/erro e mensagem (erros de
  compilação incluídos), além do toolchain detectado.
- **Erros de carga/compilação C++ e Java** aparecem na aba Registro do Console e são
  publicados no registro estruturado compartilhado. A mensagem contextual do
  componente mantém o erro do seu fonte; corrija-o e carregue o script de novo.
- Se um callback do script lançar uma exceção durante a execução, o motor guarda
  o detalhe no estado do componente, publica-o como `SCRIPT_CALLBACK_FAILED` e
  deixa de invocar esse comportamento até que seja recarregado. O resto da cena
  continua executando.
- Ao fechar a aplicação, os comportamentos são descarregados sem disparar
  `onStop`; os backends (incluindo a JVM) são desligados depois.

### Editor de texto e scripts

Um duplo clique num arquivo de texto ou script do explorador (`.txt`, `.md`,
`.json`, `.cpp`, `.h`, `.java`, `.html`, `.css`, `.js`, `.glsl`, `.vert`,
`.frag`, `.xml`, `.csv`, `.ini`, `.yml`, `.lua`...) o abre na janela **Editor
de texto** (também em **Janelas → Editor de texto**). Os demais arquivos
continuam abrindo com o aplicativo do sistema.

- Uma aba por arquivo, com realce de sintaxe para C/C++/Java/JS, GLSL e Lua.
- **Ctrl+S** com a janela em foco salva a aba ativa (além do salvamento do
  projeto de sempre). O salvamento é atômico: uma interrupção no meio não
  trunca o arquivo.
- Uma aba com alterações não salvas fica marcada; ao fechá-la, pergunta
  **Salvar / Descartar / Cancelar**.
- Se outro programa alterar o arquivo, a aba recarrega sozinha; se você tinha
  alterações não salvas, avisa e oferece **Recarregar** ou **Ignorar**.
- Ctrl+Z / Ctrl+Y dentro do editor desfazem e refazem o texto (não a cena).

---

## 17. Terminal integrado

A aba **Terminal** da janela **Console** abre um shell do sistema dentro do editor.
Por padrão o Console fica acoplado na área inferior e também pode ser mostrado ou
ocultado em **Janelas → Console**; a outra aba, **Registro**, tem as ferramentas
externas, os scripts da cena e o log de diagnósticos. Seu diretório de trabalho é a raiz do projeto ativo; ao trocar de
projeto, a sessão anterior é encerrada.
Ocultar o painel mantém a sessão em execução.

Selecione um shell no menu do painel e pressione **Iniciar**. Clique na área do
terminal e digite diretamente; **Enter** executa o comando, **Ctrl+C** envia o
sinal de interrupção, e as setas, **Tab**, **Backspace**, **Delete**, **Home**,
**End** e **Escape** são enviadas como teclas de terminal.
O botão **Interromper** também envia Ctrl+C; **Encerrar sessão** termina o
shell e os processos associados; a saída que o shell chegar a emitir ao fechar
é mostrada no painel mesmo assim, e a sessão começa com a grade do tamanho real
do painel.

No Windows é possível escolher `cmd.exe`, Windows PowerShell (`powershell.exe`)
ou PowerShell (`pwsh.exe`, se estiver instalado). No Linux é possível escolher
Bash, `sh` ou Zsh (se estiver instalado). O Windows requer ConPTY, disponível a
partir do Windows 10 versão 1809 ([requisito oficial do CreatePseudoConsole](https://learn.microsoft.com/en-us/windows/console/createpseudoconsole)).

O painel mantém uma grade de células e processa UTF-8, movimento do cursor,
apagamento e rolagem de tela, cores ANSI de 16 entradas, visibilidade do cursor
e tela alternativa. O terminal responde a consultas de estado e de posição do
cursor. A emulação cobre as sequências VT de uso comum; não implementa extensões
como cores true-color/256, mouse, área de transferência nem todas as convenções
de cada emulador. Alguns aplicativos TUI podem exigir funções que o painel ainda
não oferece.

---

## 18. Mods do editor (.fmod)

Um **mod** é um pacote que estende o editor: adiciona painéis e ferramentas que
o motor não traz de fábrica. Os mods se aplicam **apenas ao editor**; os jogos
exportados não levam mods.

### 18.1 Pastas de mods

O motor lê duas pastas, e as duas são opcionais:

- `<raizDeDados>/Mods/` — mods **globais**, disponíveis para qualquer projeto.
  A pasta é criada ao iniciar o editor.
- `<projeto>/Mods/` — mods do **projeto ativo**; são lidos apenas enquanto esse
  projeto está aberto. A pasta é criada ao criar o projeto.

As duas são percorridas ao iniciar o editor. O resultado é informado no painel
de estado/log: um resumo por âmbito (`mods de motor encontrados: N` e `mods de
proyecto encontrados: M`, cada um só se houver pelo menos um) e, para cada
pacote rejeitado, o nome do mod e a causa.

Depois, os pacotes válidos são **carregados**: seu binário é extraído para o
cache (`<raizDeDados>/cache/mods/<id do mod>/`) e aberto, e o mod recebe sua
inicialização. A carga é informada à parte, porque um pacote pode ser válido e
seu binário não: `mods nativos cargados: N` diz quantos ficaram na memória, e
cada mod que não pôde ser carregado aparece com sua causa (`mod no cargado:
...`). Ao sair do editor, os mods são desligados na ordem inversa da carga e
seus binários são fechados.

### 18.2 Instalação

A instalação é **manual**: copie ou arraste o arquivo `.fmod` para a pasta de
mods correspondente. O motor não baixa nada da rede.

### 18.3 Formato do pacote

Um `.fmod` é um arquivo **ZIP** com extensão própria (pode ser aberto com
qualquer ferramenta ZIP). O nome do arquivo é livre; a única fonte de verdade é
o manifesto. O pacote contém:

```
autor.mimod_1.0.0.fmod
├── ManifiestoMod.json       ← obligatorio, en la raíz del ZIP
├── icono.png                ← opcional
└── bin/                     ← el binario del mod (.dll en Windows, .so en Linux)
```

A extração rejeita caminhos que escapem da pasta de destino (`..` ou caminhos
absolutos): um pacote não pode escrever fora do seu cache.

### 18.4 Manifesto

`ManifiestoMod.json` declara a identidade do mod e com o que ele pode conviver:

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

- `id` é estável, no formato `Autor.Nome`. Um mesmo `id` **duas vezes** (na
  mesma pasta ou entre a global e a do projeto) é erro: todas as instâncias com
  esse id são rejeitadas.
- `version` e `versionMin` usam `X.Y.Z`. `versionMotor` é um intervalo contra a
  versão do motor (`>=1.0.0 <2.0.0`), para não carregar binários incompatíveis.
- `tipo` só aceita `"nativo"` na v1. `"contenido"` está reservado para o
  futuro.
- O `orden` de uma dependência é `antes`, `despues` ou `ninguno`: os mods são
  carregados em ordem topológica e um ciclo entre dependências é rejeitado.
- `icono`, `dependencias` e `conflictos` são opcionais.
- `puntoEntrada` é o caminho do binário **dentro do pacote**. É uma única
  string: o pacote leva um binário por plataforma, então um `.fmod` é montado
  para o sistema em que será instalado.

### 18.5 A API do mod

Um mod nativo é uma biblioteca compartilhada (`.dll` no Windows, `.so` no
Linux) que exporta uma função de entrada:

```cpp
extern "C" FUNSHI_MOD_EXPORT int funshi_mod_api(FunshiMods::IMod** salida);
```

Retorna a versão da API com que foi compilado, ou `0` se não puder trabalhar
com o motor; o motor rejeita os que declaram uma versão de API posterior à que
ele oferece. A interface do mod é uma tabela de ponteiros para função (`init`,
`update`, `dibujar`, `shutdown`, `nombre`, `versionStr`), todas opcionais. O
motor não expõe objetos: passa uma tabela de serviços e, em cada desenho, um
contexto com o contexto do ImGui e o tamanho da área. O mod que desenha chama
`ImGui::SetCurrentContext(ctxImgui)` antes de pintar.

A tabela de serviços é *append-only*: os campos novos vão no final. A única
diferença em relação às tabelas de API de scripts é que **a versão vem
primeiro**, para que um mod compilado contra uma versão anterior sempre leia sua
versão no mesmo offset. Os serviços oferecidos são:

| Serviço | O que faz |
|---|---|
| `version` | Versão da API de mods que o motor oferece (primeiro, offset fixo). |
| `registrarPanel(id, titulo, dibujar, datos)` | Registra um painel de GUI do mod. Retorna se foi registrado. |
| `contarObjetos()` | Objetos que há na cena aberta. |
| `obtenerObjeto(indice, salida)` | Dados de um objeto (nome, id, se tem collider, quantos componentes tem). |
| `contarComponentes(indiceObjeto)` | Componentes que um objeto da cena tem. |
| `obtenerComponente(indiceObjeto, indiceComponente, salida)` | Dados de um componente (seu tipo). |
| `nombreProyecto()` | Nome do projeto aberto (string vazia se não houver nenhum). |
| `contextoImGui()` | Contexto do ImGui do motor, opaco: o mod o passa para `ImGui::SetCurrentContext()` para desenhar com ele. |

### 18.6 Painéis dos mods

Um mod pode abrir suas próprias janelas dentro do editor. Elas são registradas
com `registrarPanel()` a partir de `init()` (ou de `update()`, a quente): cada
painel recebe um identificador (único dentro do mod), um título visível e o
callback que desenha seu conteúdo.

O motor abre a janela do painel, entrega a ela o contexto de desenho (o contexto
do ImGui, o tamanho da área disponível e o delta do frame) e salva o estado
aberto/fechado junto com o resto das janelas do editor. Por isso as janelas dos
mods também aparecem no menu **Janelas** da barra principal, com sua caixa de
seleção, e seu estado é salvo com o projeto.

Um mod que implementa `dibujar()` não precisa registrar nada: o motor abre para
ele uma janela própria, com o nome visível do mod como título, e chama
`dibujar()` dentro dela a cada frame.

Quando o mod é descarregado, seus painéis são retirados: o editor nunca desenha
uma janela cujo binário já foi fechado.

### 18.7 Como criar um mod

Um mod é um **projeto à parte**: não é compilado com o motor nem entra no seu
repositório nem no instalador. É compilado separadamente, e o resultado é um
`.fmod` que se copia para a pasta de mods do motor.

**1. O projeto.** O mod usa apenas a API pública do motor (`src/Mods/ApiMod.h`,
um cabeçalho com tabelas POD) e **sua própria cópia do ImGui**: não pode linkar
contra o motor (é um executável, não uma biblioteca), e o contexto do ImGui que
usa é o do motor, entregue a ele como opaco. Por isso ele precisa compilar **as
mesmas fontes do ImGui que o motor usa**, para que as estruturas do contexto
coincidam na memória; se o motor atualizar o ImGui, o mod é recompilado.

**2. O código.** O binário exporta um único símbolo, com a interface do mod numa
tabela de ponteiros para função:

```cpp
extern "C" FUNSHI_MOD_EXPORT int funshi_mod_api(FunshiMods::IMod** salida);
```

Retorna a versão da API com que foi compilado (`0` se não puder trabalhar com
esse motor). A interface tem `init`, `update`, `dibujar`, `shutdown`, `nombre`
e `versionStr`, todas opcionais. A partir de `init()` o mod registra seus
painéis com `registrarPanel()` e os desenha com widgets do ImGui, depois de
definir o contexto que o motor lhe entrega:

```cpp
ImGui::SetCurrentContext(static_cast<ImGuiContext*>(contexto->ctxImgui));
```

**3. O manifesto.** O pacote leva um `ManifiestoMod.json` na raiz com os campos
do § 18.4. O campo `puntoEntrada` é o caminho do binário **dentro do pacote**
(por exemplo `bin/MiPrimerMod.dll`), com `/` como separador.

**4. O empacotamento.** O `.fmod` é um ZIP (pode ser inspecionado com qualquer
ferramenta ZIP) com esta estrutura:

```
MiPrimerMod.fmod
├── ManifiestoMod.json
└── bin/
    └── MiPrimerMod.dll
```

**5. A instalação.** Copiar o `.fmod` para a pasta de mods do motor (ao lado do
executável) e reiniciar o editor: os mods são carregados ao iniciar.

Um `.fmod` é para um sistema: o pacote leva um binário por plataforma, então é
preciso compilá-lo na plataforma de destino.

### 18.8 Confiança

Os mods são carregados com **confiança total**: não há assinatura nem sandbox,
como em outros motores com mods. Um mod é código que roda dentro do editor, com
as mesmas permissões. Instale apenas pacotes de autores em quem você confia; o
motor não consegue distinguir um mod benigno de um malicioso.

### 18.9 Estado ativo

O estado ativo de cada mod é salvo por âmbito: os mods do motor na configuração
geral do editor (`Configuracion.json`) e os do projeto na configuração do
projeto (`ConfiguracionProyecto.json`). Um mod que não está no mapa é
considerado ativo por padrão.

### 18.10 Atualização e alcance desta versão

Não há hot reload: os mods são carregados ao iniciar e descarregados ao sair.
Atualizar um mod é substituir seu `.fmod` e reiniciar o editor. Esta versão
cobre **o pacote, a carga e os painéis**: descobre, valida e ordena os pacotes,
extrai o binário de cada um para o cache, abre-o e o inicializa; o mod recebe a
tabela de serviços, é atualizado uma vez por frame e pode registrar painéis de
GUI próprios.

---

---

## 19. API de inspeção da cena

O motor publica um contrato para que uma ferramenta externa possa ler e
modificar uma cena sem abrir o editor. A ferramenta que o consome hoje é a
**CLI** (`FunshiEngineCLI`), que é um **projeto à parte**: o motor publica a
API e a CLI a usa; não há nenhum executável de linha de comando neste
repositório.

O contrato fica em `FunshiEngineGL/src/Inspeccion/`:

| Arquivo | O que oferece |
|---|---|
| `ApiEscena.h` | O contrato `IApiEscena`, as visões e `versionApiEscena` |
| `PropiedadesComponentes.h/.cpp` | As variáveis de cada tipo de componente |
| `TextoValor.h/.cpp` | As conversões entre texto e valor |
| `InspeccionEscena.h/.cpp` | A implementação sobre a cena e o editor |

### 19.1 Versão do contrato

`versionApiEscena` versiona o contrato de inspeção. É **independente** da
versão dos scripts (`versionRuntimeScript`): subir uma não recompila os
scripts dos projetos nem invalida seu cache. Uma ferramenta verifica o número
ao iniciar e avisa se não coincidir com o que espera.

### 19.2 Consultar a cena

`listarObjetos(filtro)` retorna os objetos da cena que atendem ao filtro. Os
filtros se acumulam (combinam-se entre si):

| Filtro | O que seleciona |
|---|---|
| `componente` | Objetos que têm esse componente (aceita-se o nome canônico e os aliases, como `Camera` para `CameraComponent`) |
| `etiqueta` | Objetos com essa etiqueta (tag) exata |
| `nombre` | Por nome exato, ou parcial se `nombreParcial` estiver ativo (não diferencia maiúsculas) |
| `id` | Um objeto específico |
| `tipoObjeto` | Por tipo: `SimpleObject`, `Modelos3D`, `GameObject`... |
| `limite` | Máximo de objetos retornados (0 = sem limite) |

De cada objeto retorna-se o id, nome, etiqueta, tipo, id do pai, posição local,
posição global (composta com a dos pais), quantidade de componentes e o número
de componentes que tem.

`componentesDe(id)` retorna os componentes do objeto com suas variáveis e o
valor atual de cada uma. `objetoPorId(id)` retorna o objeto, ou nada se não
existir.

### 19.3 Modificar a cena

Toda mutação passa pelo gerenciador de comandos do editor, então é desfeita
igual a no editor. As operações que falham não deixam a cena pela metade:
retornam `false` e o motivo.

| Operação | O que faz |
|---|---|
| `crearObjeto(nombre, idPadre)` | Cria um objeto simples. Se o nome já estiver em uso, recebe um sufixo numérico (`Enemigo 2`) |
| `establecerEtiqueta(id, etiqueta)` | Define a etiqueta (tag) |
| `crearComponente(id, tipo)` | Adiciona um componente. Respeita os pré-requisitos do catálogo (um `RigidBody` precisa de um `Collider`) e não admite dois componentes do mesmo tipo |
| `quitarComponente(id, tipo)` | Remove um componente |
| `asignarVariable(id, tipoComponente, variable, valor)` | Escreve uma variável de um componente |
| `guardarEscena(prefijo)` / `cargarEscena(prefijo)` | Salva e carrega a cena |

A cena é salva com um **prefixo** de caminho, igual ao motor ao salvar um
projeto: o índice fica em `<prefixo>BBDDObjetos.txt` e os binários de cada
objeto na pasta `<prefixo>/`.

### 19.4 Variáveis e seu formato

O valor de uma variável é texto, e o motor o interpreta segundo o tipo da
variável:

| Tipo | Como se escreve | Exemplo |
|---|---|---|
| `Entero` | Um inteiro | `12` |
| `Flotante` | Um número (`nan` e infinitos são rejeitados) | `1.5` |
| `Booleano` | `true`/`false` (ou `1`/`0`) | `true` |
| `Texto` | O texto tal como está | `assets/sonido.ogg` |
| `Vec2`, `Vec3`, `Vec4` | Os números separados por espaços ou vírgulas | `1 2 3` |
| `Enumeracion` | Um dos valores aceitos | `Puntual` |

As variáveis disponíveis por tipo de componente (entre parênteses, os valores admitidos ou o intervalo; um valor fora do intervalo é rejeitado com o motivo e a cena não muda):

| Componente | Variáveis |
|---|---|
| `Transform` | `position`, `scale`, `rotationAngle`, `rotationAxis` |
| `RigidBody` | `mass`, `active`, `useGravity`, `gravityScale`, `friction`, `sensor`, `layer`, `ccd`, `canSleep`, `freezePositionX/Y/Z`, `freezeRotationX/Y/Z` |
| `Light` | `type` (`Direccional`, `Puntual`, `Spot`), `ambient`, `diffuse`, `specular`, `attenuationConstant`, `attenuationLinear`, `attenuationQuadratic`, `spotCutOff` |
| `CameraComponent` | `fov` (1 a 179), `projection` (`Perspectiva`, `Ortografica`), `orthoSize` (> 0), `nearPlane` (> 0), `farPlane` (> 0), `speed` (>= 0), `pintar` (pré-visualização ao vivo) |
| `Material` | `ambient`, `diffuse`, `specular`, `emission`, `shininess`, `diffuseMap`, `specularMap`, `normalMap`, `emissionMap` |
| `Materiales` | `selectedRegion` |
| `Color` | `color` |
| `Grid` | `visible`, `color`, `size`, `separation` |
| `SpriteRenderer` | `texturePath`, `tint`, `size`, `uvRect` |
| `AudioSource` | `clipPath`, `volume`, `loop`, `autoplay` |
| `Musica` | `volume`, `fadeDuration`, `autoplay`, `repeatList` |
| `InterfaceComponent` | `htmlPath`, `active`, `anchor`, `offset`, `autoSize`, `size`, `z` |
| `Canvas` | `orden`, `renderMode` (`Pantalla`, `Camara`, `Mundo`), `camera` (nome do objeto com a câmera; vazio: a ativa do jogo), `planeDistance` (> 0), `pixelsPerUnit` (> 0) |
| `EsfereCollider`, `CubeCollider` | `radius`, `visibleInScene` |
| `CapsuleCollider` | `radius`, `height`, `axis` (`X`/`Y`/`Z`), `visibleInScene` |
| `MallaCollider`, `TilemapCollider`, `TerrenoCollider` | `visibleInScene` |
| `Skybox` | `visible`, `facePositiveX/NegativeX/PositiveY/NegativeY/PositiveZ/NegativeZ` |
| `Animador2D` | `columns`, `rows`, `firstFrame`, `lastFrame`, `fps`, `loop`, `playing` |
| `Model` | `path` |
| `Script` | `sourcePath`, `componentName`, `deferredLoad` |
| `Tilemap` | `tilesetPath` |
| `Terreno` | `dataPath`, `size`, `detailDistance`, `resolution` (vértices por lado, 2^n + 1), `layerCount`, `layers` (a lista em JSON: `[{"name", "color": [r, g, b], "texture", "textureSize"}]`) e, para as quatro primeiras camadas, `layer0Color`…`layer3Color`, `layer0Texture`…`layer3Texture`, `layer0TextureSize`…`layer3TextureSize` |

Notas:

- A rotação do motor é um ângulo global mais um eixo: por isso é exposta em
  duas variáveis (`rotationAngle` em graus e `rotationAxis`) em vez de uma só.
- As cores do material são RGB: o motor força o canal alfa para 1.
- Alterar a variável `sourcePath` de um `Script` descarta o comportamento
  carregado, então o motor o compila de novo.
- Os valores são **validados antes** de serem aplicados: um texto que não se
  encaixa no tipo (por exemplo `abc` numa variável numérica) é rejeitado com
  seu motivo e a cena não muda.

---

---

## 20. Partículas e efeitos

Um **emissor de partículas** é um componente: é adicionado a qualquer objeto a
partir do inspetor (aba "Adicionar componente") e solta partículas na posição
do objeto. Sem mais nada, cada partícula é um quad de cor sólida que sai
disparado na direção do emissor e se apaga ao terminar sua vida.

### 20.1 O que se pode editar

O painel do emissor tem:

| Campo | O que faz |
|---|---|
| Ativo | Desliga ou liga a emissão sem remover o componente |
| Partículas por segundo | Quantas partículas solta por segundo |
| Vida mínima / Vida máxima | Quanto vivem (em segundos) |
| Velocidade mínima / Velocidade máxima | A que velocidade saem (unidades de mundo por segundo) |
| Tamanho mínimo / Tamanho máximo | Com que tamanho nascem (unidades de mundo) |
| Cor | A cor com que nascem |
| Direção | O eixo do cone de emissão |
| Dispersão | Quanto o cone se abre (0 = todas na direção, 1 = cone de 90 graus) |
| Gravidade | A aceleração constante aplicada a elas |
| Atrito | A fração de velocidade que perdem por segundo |
| Rotação / Velocidade de rotação | O giro do quad |
| Caminho (perfil de efeito) | O JSON do efeito (opcional): escrito à mão ou atribuído arrastando o `.json` do explorador de conteúdo; **Remover** o limpa |
| Textura da partícula | Imagem que substitui a textura do perfil ao desenhar (atribuída arrastando-a do explorador; opcional) |

As partículas são desenhadas depois dos sprites, com mistura aditiva, e não
escrevem profundidade: a ordem de desenho decide a sobreposição.

### 20.2 O perfil de efeito

Um perfil é um arquivo JSON que descreve um efeito completo: a textura, a vida,
a velocidade, a gravidade e as **curvas de tamanho e cor** ao longo da vida.
Com perfil, seus valores prevalecem sobre os do emissor (exceto a taxa, que
continua sendo do emissor).

O formato:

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

- `vida` e `velocidad` são pares `[mínimo, máximo]`.
- `aceleracion` é uma tripla (x, y, z).
- `tamanos` são os multiplicadores de tamanho por ponto da curva: o primeiro é
  o nascimento e o último a morte; entre eles a interpolação é linear. Um
  tamanho de 0.4 que sobe para 1.2 faz a partícula crescer.
- `colores` são as cores RGBA por ponto da curva, com a mesma convenção. Uma
  cor que vai para alfa 0 faz a partícula se apagar.

Todos os campos são opcionais. Se o JSON estiver mal escrito (um intervalo
invertido, uma cor com menos de quatro componentes), o emissor fica sem perfil
e o painel mostra o motivo.

O caminho do perfil é salvo **relativo à pasta de assets** do projeto, igual
às texturas dos materiais.

### 20.3 A janela Animações e partículas

A janela **Animações e partículas** (menu **Janelas**) é a oficina dos efeitos:
configura o perfil sem precisar ter um objeto à frente e gera o arquivo que
depois é arrastado sobre um emissor.

- **Aba Partículas**: edita o perfil em curso (nome, vida, velocidade,
  aceleração, atrito, textura e as curvas de tamanho e cor, um ponto por
  linha). O botão **Gerar perfil** o grava como `Particulas/<nome>.json`
  dentro dos assets do projeto: ele aparece no explorador de conteúdo e de lá é
  arrastado sobre o campo de perfil de um `EmisorParticulas`. Gerar exige um
  nome válido e não sobrescreve um efeito existente.
- Arrastar um `.json` de perfil sobre a área de carga da aba o traz de volta
  ao editor para retocá-lo e regerá-lo.
- Os **prefabs** são gerenciados na **Hierarquia**: são instanciados
  arrastando seu `.prefab` sobre o painel e salvos com clique direito sobre o
  objeto (**Criar prefab**). O fluxo completo está no capítulo 4, "Prefabs:
  reutilizar hierarquias completas".
- **Aba Animações**: indica onde se configura uma animação 2D (o inspetor do
  componente `Animador2D`); a oficina própria de animações chegará junto com um
  formato de asset para elas.

### 20.4 Como é executado

A simulação roda no editor e no jogo: um efeito é visto enquanto é editado. O
número de partículas vivas é limitado (4000 por padrão), então um efeito com
muitos emissores não consegue afundar o frame: ao chegar ao limite, a partícula
mais velha é descartada.

As partículas são **cinemáticas**: não colidem com a física. Se um efeito
precisar quicar, seria necessário consultá-lo contra o mundo.

### 20.5 A partir do console

O emissor é só mais um componente, então a API de inspeção (seção 19) o altera
como qualquer outro: `scene.component.create` com o tipo `EmisorParticulas`, e
`scene.component.set` com suas variáveis (`rate`, `lifeMin`, `lifeMax`,
`speedMin`, `speedMax`, `sizeMin`, `sizeMax`, `color`, `direction`,
`dispersion`, `gravity`, `drag`, `rotation`, `rotationSpeed`, `profilePath` e
`active`).

---

## 21. Interface de jogo nativa (Canvas)

A seção 9 descreve a interface **web** (uma página `.html` exibida dentro do
jogo). Esta descreve a interface **nativa**: painéis, imagens, textos e botões
que o motor desenha, sem navegador no meio e sem que seja preciso saber HTML.

As duas convivem: uma cena pode ter uma interface web e um ou vários Canvas.

### 21.1 Criar a interface

- Clique com o botão direito na hierarquia ou na vista da cena, menu
  **Interface**: **Canvas**, **Painel**, **Imagem**, **Texto** ou **Botão**.
- Se o objeto selecionado estiver dentro de um Canvas, o elemento novo é criado
  como filho dele. Se não, um Canvas novo é criado e o elemento vai dentro.
- O **Botão** vem com um filho de texto com o rótulo, esticado sobre todo o
  botão.
- Cada elemento é um objeto da hierarquia: é renomeado, reordenado, ativado ou
  desativado e desfeito como qualquer outro objeto. Um objeto desativado fica
  oculto junto com seus filhos.
- Os componentes de interface (`RectTransformUI`, `ImagenUI`, `PanelUI`,
  `TextoUI` e `BotonUI`) só são adicionados a um objeto que tenha um `Canvas`
  ou que esteja pendurado em um.
- **Na vista da cena**: ao selecionar um Canvas ou um dos seus elementos, a
  vista mostra a tela do Canvas num quadro do tamanho da sua resolução de
  referência (com o simulador de telefone, a tela do telefone). Com esses
  objetos o gizmo 3D não aparece, e o inspetor oculta a seção Transformação,
  porque a posição é dada pelo retângulo.
  - Clicar num elemento o seleciona e arrastá-lo o move. É escolhido o
    elemento do mesmo nível da seleção; o clique duplo entra no filho que está
    embaixo (por exemplo, o rótulo de um botão). Clicar numa área vazia do
    quadro seleciona o Canvas.
  - As alças do elemento selecionado mudam o seu tamanho com a borda oposta
    parada. O ponto é o pivô: arrastá-lo não move o elemento. Os losangos
    marcam as âncoras. Cada mudança se desfaz com Ctrl+Z.

### 21.2 Componentes

- **Canvas**: a raiz de uma interface.
  - **Modo**: **Tela** (por cima de todo o jogo), **Câmera** (num plano à
    frente de uma câmera) ou **Mundo** (uma placa dentro da cena). Os dois
    últimos são explicados na seção 21.6.
  - **Ordem de desenho**: entre vários Canvas, o de maior ordem fica por cima.
  - **Escala**: **Pixels constantes**, com um **Fator de escala** fixo, ou
    **Escalar com a tela**, com uma **Resolução de referência** e um valor
    **Largura ou altura** que vai de seguir a largura (0) a seguir a altura
    (1).
- **RectTransformUI**: o retângulo do elemento em relação ao do pai.
  - **Âncora mínima** e **Âncora máxima**: frações de 0 a 1 a partir do canto
    superior esquerdo do pai. Se coincidem, o elemento fica preso a esse ponto;
    se diferem, estica com o pai e o tamanho se soma ao trecho. As
    predefinições oferecem as nove posições e **Esticar**.
  - **Pivô**: o ponto do elemento que é colocado na âncora.
  - **Posição** e **Tamanho**: em pixels da resolução de referência.
- **PanelUI**: um retângulo de cor. **Bloqueia o mouse** decide se ele esconde
  os cliques do que está embaixo.
- **ImagenUI**: uma textura tingida por uma cor. O caminho é salvo relativo à
  pasta de assets.
- **TextoUI**: texto, tamanho da fonte, cor, alinhamento (esquerda, centro ou
  direita) e **Quebrar linhas**. O tamanho escala com o Canvas.
- **BotonUI**: cores normal, com o mouse em cima e pressionado, e
  **Interativo**. Se o objeto tiver uma `ImagenUI`, o botão usa a textura dela
  e toma sua cor como tinta. Um botão não interativo aparece atenuado e não
  recebe cliques.

Um objeto sem `RectTransformUI` não desenha nada, e seus filhos são colocados
em relação ao retângulo do pai dele.

### 21.3 Ordem e mouse

Dentro de um Canvas o desenho segue a ordem da hierarquia: o pai antes dos
filhos e, entre irmãos, o de mais abaixo fica por cima. O posicionamento é
recalculado sozinho quando o tamanho da janela muda.

O botão é o único elemento interativo. O elemento mais acima que está sob o
ponteiro fica com o mouse: se for um botão recebe o clique, e se for um painel
ou uma imagem que bloqueia o mouse, esconde o que está embaixo. Enquanto o
ponteiro está sobre a interface, **o jogo deixa de girar a câmera com o
mouse**.

O clique é entregue **por consulta**, não por callback: um script pergunta em
sua atualização se o botão foi pressionado neste frame. O estado é apagado ao
fim do frame, então um clique não se repete.

### 21.4 A partir dos scripts

O handle da interface é o objeto que tem o `Canvas`, e cada widget é um
elemento filho buscado pelo seu **nome**, em qualquer profundidade. Em C++ é
possível declarar o campo e arrastar o Canvas do seu inspetor (botão
**Atribuir interface a um script**):

```cpp
// El campo apunta al objeto del Canvas arrastrado.
REFLECT_COMPONENTE(hud, "Canvas")
```

E também é possível obtê-la pelo nome do objeto:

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

`interfazNativaDeObjeto` aceita o nome do objeto do Canvas ou o de qualquer
objeto pendurado nele. `interfazNativaEstablecerVisible` ativa ou desativa o
objeto do Canvas, e `interfazNativaEstablecerTexto` muda o `TextoUI` do
elemento ou, se ele não tiver, o do primeiro texto que houver dentro (como o
rótulo de um botão).

As funções estão na tabela de serviços da seção 13.4 (C++) e na tabela da
seção 15.2 (Java). Todas toleram um handle nulo (não fazem nada) e devolvem
`false` se nenhum elemento tiver esse nome.

### 21.5 Diferenças em relação à interface web

- A nativa não precisa de nenhum motor de navegador: o motor desenha os
  elementos com seu próprio desenho de tela.
- A tipografia é a da fonte que vem com o motor, escalada por elemento. Ainda
  não há TTF própria.
- O posicionamento é em relação à **janela**, não ao viewport 3D: no editor,
  com os painéis visíveis, o Canvas aparece por cima deles.
- Os elementos são buscados pelo nome; não há uma árvore de estado com JSON
  como na interface web.
- As cenas salvas com o componente anterior de interface nativa
  (`UIComponent`) carregam sem ele: o motor avisa e a interface é refeita com
  um Canvas.

### 21.6 Canvas no espaço: modos Câmera e Mundo

Os modos **Câmera** e **Mundo** desenham o Canvas num plano da cena 3D em vez
de por cima da janela. Os elementos, a escala e os scripts são os mesmos do
modo Tela.

- **Câmera**: o Canvas ocupa um plano à frente de uma câmera, na **Distância**
  escolhida (em unidades de mundo), e preenche exatamente o que essa câmera vê.
  Serve para um HUD que fica atrás dos objetos mais próximos que o plano, ou
  para uma interface com perspectiva.
  - **Câmera**: o objeto com a câmera. Com **Câmera ativa do jogo** segue a que
    estiver ativa a cada momento. Se o nome não existir, o inspetor avisa e é
    usada a ativa.
  - Só é visto pela sua câmera. O editor também o mostra na sua vista, à frente
    dessa câmera, para poder montá-lo.
- **Mundo**: o Canvas é uma placa dentro da cena, no plano XY do seu Transform
  e voltado para +Z. Move-se, gira e escala com o gizmo como qualquer objeto, e
  os seus elementos o acompanham.
  - **Pixels por unidade**: quantos pixels da resolução de referência cabem
    numa unidade de mundo. Com 100, um Canvas de 400 × 200 mede 4 × 2 unidades.
  - O tamanho do Canvas é a sua resolução de referência e não muda com a
    janela.
- **Profundidade e texto**: os objetos mais próximos tapam o Canvas. O texto é
  desenhado com a fonte Noto Sans que vem com o motor e fica nítido de perto e
  de longe. Ao exportar, o jogo leva a fonte na pasta `Fuentes`.
- **Mouse**: o clique é calculado com um raio a partir da câmera ativa, e um
  colisor (`CubeCollider` ou `EsfereCollider`) mais próximo que o Canvas o
  bloqueia. Os Canvas do modo Tela recebem o mouse antes de todos. Depois, se
  vários Canvas ficam sob o ponteiro, vão primeiro os do modo Câmera e depois do
  mais próximo ao mais distante. Um elemento que bloqueia o mouse o corta para
  os de trás; uma área vazia o deixa passar.
- **Multijogador**: a rede do motor não replica objetos; cada jogador carrega
  a mesma cena e desenha os seus Canvas. Uma placa no modo Mundo é vista por
  todos, cada um pela sua câmera, e um HUD no modo Câmera é só do jogador
  local. Uma mudança feita por script (um texto, ocultar o Canvas) fica nessa
  máquina: para que os outros a vejam, o script a envia com `redEnviar` e cada
  um a aplica ao recebê-la. Os cliques são sempre locais. Para um HUD, convém
  deixar a câmera em **Câmera ativa do jogo**: se os avatares de outros
  jogadores tiverem uma câmera com o mesmo nome, o nome poderia escolher uma
  delas.
- **No editor**: o Canvas aparece na vista de cena. Clicar num elemento o
  seleciona e arrastá-lo o move sobre o plano do Canvas; Ctrl+Z desfaz. Clicar
  numa área vazia seleciona o Canvas. A vista marca o contorno do Canvas e o do
  elemento selecionado.

---

## 22. Efeitos de tela

Um efeito de tela é um fragment shader do projeto (`.frag` ou `.glsl`)
aplicado sobre a imagem já desenhada da cena: vinheta, tinta, câmera lenta,
ruído, desfoque, o que o shader fizer. O motor não traz efeitos próprios; traz
a cadeia que os aplica, o componente que os coloca na cena e o espaço de
trabalho para escrevê-los.

### 22.1 O componente EfectoPantalla

É adicionado como qualquer componente (**Adicionar componente** →
**EfectoPantalla**) e um objeto pode ter vários.

- **Shader**: o fragment do projeto (arraste-o do explorador).
- **Modo Câmera**: o efeito aparece sempre na **Câmera** escolhida (ou na
  câmera ativa do jogo).
- **Modo Zona**: o efeito aparece quando a câmera está dentro de uma **Caixa**
  ou de uma **Esfera** do **Tamanho** indicado, centrada no objeto e que gira e
  escala com seu Transform. **Distância de mistura**: unidades fora da zona em
  que o efeito vai aparecendo aos poucos.
- **Intensidade** (0 a 1), **Fade de entrada** e **Fade de saída** em segundos.
- **Ordem**: os efeitos são aplicados do menor para o maior. **Prioridade**: se
  duas zonas usam o mesmo shader, vence a de prioridade mais alta.
- **Pré-visualizar no editor**: o efeito também aparece na vista da cena.
- **Parâmetros**: o Inspector lê os `uniform` que o shader declara e os mostra
  para edição (float, vec2, vec3, vec4, cor e textura). Um `vec4` com a palavra
  `color` no comentário é editado como cor. Se o shader mudar, a lista se
  atualiza sozinha.

Os efeitos dos scripts são aplicados depois dos do componente.

### 22.2 Escrever um efeito

O fragment inclui `efecto_comun`, que traz a imagem e as funções de ajuda.
`uIntensidad` vai de 0 a 1: o efeito deve misturar com a imagem original
segundo esse valor, para que os fades funcionem.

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

- Entradas: `vUv` (coordenada de 0 a 1), `uEscena` (a imagem), `uResolucion`
  (pixels), `uTiempo` (segundos de jogo), `uTiempoEfecto` (segundos desde que o
  efeito aparece), `uIntensidad` e `uParametros` (vec4 definido pelos scripts).
- Ajudas: `muestra(uv)`, `luminancia(color)`, `azar(p)`, `ruido(p)`,
  `ruidoFractal(p)`, `desenfoque(uv, radio)`, `distanciaCentro(uv)`,
  `vineta(uv, fuerza)` e `cuadroCine()`.
- Ao salvar o arquivo, o jogo em Play o recarrega sozinho. Se não compilar, o
  efeito é ignorado e o erro fica no console; o espaço de trabalho Efectos o
  mostra enquanto você escreve.

### 22.3 O espaço de trabalho Efectos

A aba **Efectos** (`Ctrl+4`) é a oficina dos shaders:

- À esquerda, os `.frag` e `.glsl` do projeto e **Novo efeito**, que cria
  `Efectos/<nome>.frag` a partir de um modelo.
- No centro, o fragment com destaque GLSL. **Salvar** ou `Ctrl+S`. Os erros de
  compilação aparecem abaixo do código.
- À direita, a pré-visualização ao vivo: o efeito aplicado a um padrão de
  teste ou a uma **Imagem de teste** do projeto, com a intensidade,
  `uParametros`, o tempo (pode ser pausado) e os parâmetros do shader. Ele é
  recompilado com o que você escreve, sem salvar.
- **Adicionar ao objeto selecionado** coloca um `EfectoPantalla` com esse
  shader e os valores testados no objeto selecionado da cena (`Ctrl+Z`
  desfaz).

### 22.4 A partir dos scripts

Um script liga, desliga e ajusta efeitos sem componente. O caminho é relativo
à pasta do projeto. Eles só aparecem no jogo e são removidos ao parar a
simulação.

```cpp
// C++: entra em 0,2 s e sai em 0,5 s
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

As funções estão na tabela de serviços da seção 13.4 (C++) e na da seção 15.2
(Java). Kotlin e Rust têm as mesmas (`fijarEfectoPantalla`,
`fijar_efecto_pantalla`).

---
