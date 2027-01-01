# Referência da API — FunshiEngineGL

[Español](README.md) · [English](README.en.md) · **Português** · [Русский](README.ru.md) · [Deutsch](README.de.md) · [日本語](README.ja.md)

Referência completa das classes, structs, uniões, enums e funções do código-fonte de `FunshiEngineGL/src/`, organizada por módulo (pasta de primeiro nível). As bibliotecas de terceiros (`ImGui`, `miniaudio`, `ImGuizmo` e `External/`) não fazem parte desta referência. A arquitetura e as interações entre módulos estão descritas em [doc/uml](../uml/ArquitecturaUML.pt.md).

| Módulo | Tipos | Funções | Conteúdo |
|---|---:|---:|---|
| [Animacion](Animacion.pt.md) | 33 | 87 | Lógica de animação do motor sem dependências do OpenGL nem do ImGui: clipes de keyframes de `Transform` com carga e salvamento em JSON, dados e avaliação em CPU de esqueletos com skinning, e grafos de estados de animação com sua máquina de estados de execução. |
| [Assets](Assets.pt.md) | 21 | 127 | Carrega, armazena em cache e descreve os recursos do projeto em CPU, sem depender do OpenGL: malhas (`Mesh`, `AssetManager`, `AssimpMeshLoader`), imagens (`Image`, `TextureManager`, `StbImageLoader`), tilesets, primitivas geométricas e a tela editável de sprites. |
| [Audio](Audio.pt.md) | 13 | 144 | Subsistema de áudio do motor. |
| [Behaviour](Behaviour.pt.md) | 75 | 1143 | Sistema de scripts do motor: define a interface `IScriptBehaviour` e as tabelas de funções C (`ApiScriptGameObject` e `ScriptServices`) que os scripts C++, Rust, Java e Kotlin usam para operar sobre objetos e serviços sem vincular ao motor. |
| [Comandos](Comandos.pt.md) | 19 | 112 | Sistema de desfazer e refazer do editor baseado no padrão Command. |
| [Configuracion](Configuracion.pt.md) | 39 | 295 | Configuração persistente do editor e gerenciamento de projetos em disco. |
| [Control](Control.pt.md) | 7 | 52 | Canal de controle local do editor para ferramentas externas como a CLI. |
| [ControlVersiones](ControlVersiones.pt.md) | 7 | 45 | Integração do editor com o controle de versão do projeto por meio do `git` do sistema e da CLI `gh` do GitHub. |
| [Diagnosticos](Diagnosticos.pt.md) | 5 | 42 | Registro estruturado de diagnósticos do motor. |
| [Entity](Entity.pt.md) | 4 | 50 | Base comum dos objetos de cena. |
| [Estructuras](Estructuras.pt.md) | 17 | 180 | Estruturas de dados genéricas baseadas em templates: listas duplamente encadeadas com sentinelas e com prioridade, árvores gerais e binárias encadeadas, heaps sobre vetor e ordenação por mesclagem (merge sort). |
| [Events](Events.pt.md) | 10 | 18 | Buses de eventos publicação/assinatura do motor. |
| [ExcepcionesCPP](ExcepcionesCPP.pt.md) | 6 | 13 | Hierarquia de exceções do motor baseada em `std::runtime_error`. |
| [Exportador](Exportador.pt.md) | 16 | 120 | Exportação de projetos do editor como jogos independentes para Linux, Windows (nativo ou cruzado com MinGW) e Android. |
| [FileManager](FileManager.pt.md) | 8 | 90 | Fachada do explorador de arquivos do editor e serviços de sistema associados. |
| [Fisicas](Fisicas.pt.md) | 16 | 84 | Subsistema de simulação física do motor sobre o Bullet. |
| [GestorDeArchivos](GestorDeArchivos.pt.md) | 4 | 45 | Acesso ao sistema de arquivos para o explorador do editor: constrói com `std::filesystem` uma árvore encadeada de pastas e arquivos de um projeto e oferece operações de criar, excluir, copiar, renomear e mover. |
| [GUI](GUI.pt.md) | 149 | 1116 | Base das janelas ImGui do editor e registro centralizado de seus nomes. |
| [GUIManager](GUIManager.pt.md) | 2 | 43 | Composição central da interface do editor. |
| [Herramientas](Herramientas.pt.md) | 8 | 59 | Utilitários transversais do motor: carga e cache de ícones da interface, resolução de pastas de recursos relativas ao executável, validação de comprimentos lidos de binários, comparação de caminhos conforme a plataforma, nomes portáveis de tipos RTTI, presets de materiais e o percurso genérico de árvores para desenhar hierarquias com ImGui. |
| [Hilos](Hilos.pt.md) | 6 | 47 | Infraestrutura de concorrência do motor. |
| [Iluminacion](Iluminacion.pt.md) | 4 | 28 | Cálculo de iluminação em CPU. |
| [Input](Input.pt.md) | 14 | 127 | Entrada do motor: o gerenciador de entrada do editor sobre GLFW (atalhos, navegação e órbita da câmera, captura do cursor) e o módulo de entrada para scripts, independente do GLFW, que registra teclado, mouse, gamepad e controles de toque. |
| [Inspeccion](Inspeccion.pt.md) | 9 | 78 | API de inspeção e edição de cenas sem interface gráfica, usada pela CLI e por testes sem janela. |
| [Localizacion](Localizacion.pt.md) | 2 | 17 | Sistema de textos multilíngues do motor. |
| [Matematicas](Matematicas.pt.md) | 2 | 14 | Tipos matemáticos básicos do motor. |
| [Mods](Mods.pt.md) | 26 | 82 | Sistema de mods nativos do editor. |
| [Navegacion](Navegacion.pt.md) | 3 | 20 | Navegação de agentes sobre uma grade 2.5D. |
| [Objetos](Objetos.pt.md) | 109 | 1058 | Objetos de cena do motor: `GameObject` e suas variantes, seu identificador de runtime, nomes únicos e registro de tags. |
| [Particulas](Particulas.pt.md) | 8 | 44 | Sistema de partículas em CPU, sem dependências do OpenGL: parâmetros de emissão, estado de cada partícula, simulação com orçamento limitado e geração da geometria de quadriláteros para o renderer. |
| [Principal](Principal.pt.md) | 6 | 35 | Arquivos da raiz do código-fonte: o ponto de entrada do executável e as fases de inicialização, configuração da interface, loop principal e encerramento do editor, junto com a janela GLFW com seu contexto OpenGL e o relógio global de frames. |
| [Proyectos](Proyectos.pt.md) | 5 | 69 | Ciclo de vida do projeto ativo no editor: entrar em um projeto, criá-lo, renomeá-lo, importá-lo ou excluí-lo conforme as solicitações do menu inicial, salvar sua cena e configuração, e administrar as várias cenas do projeto por meio de seu índice. |
| [Red](Red.pt.md) | 27 | 148 | Subsistema multijogador do motor sobre UDP. |
| [Rendering](Rendering.pt.md) | 170 | 864 | Camada de abstração gráfica do motor. |
| [Runtime](Runtime.pt.md) | 3 | 32 | Pontos de entrada e núcleo de execução do jogo exportado, sem código do editor. |
| [Scenes](Scenes.pt.md) | 68 | 672 | Cena de jogo e edição do motor. |
| [States](States.pt.md) | 4 | 22 | Estado global da aplicação e regras de transição entre o menu inicial, o editor e a simulação. |
| [Terminal](Terminal.pt.md) | 9 | 77 | Terminal integrado do editor. |
| [Toolchains](Toolchains.pt.md) | 12 | 86 | Gerenciamento das ferramentas externas que o motor usa para exportar, compilar scripts e testar no Android. |
| [UI](UI.pt.md) | 19 | 71 | Interface de jogo nativa (HUD) em lógica pura, sem dependências gráficas: tipos de widgets, tela com layout por âncoras, layout e edição de elementos de Canvas, e sistema de interação com vários ponteiros. |
| [WebUI](WebUI.pt.md) | 16 | 138 | Subsistema de interfaces HTML embutidas no jogo. |

Total: 981 tipos e 7594 funções.

## Como ler a referência

- Cada módulo tem um documento próprio; dentro dele, uma seção por arquivo com link para o código-fonte.
- A assinatura de cada função é a da sua declaração: tipo de retorno, nome e parâmetros, com `static`, `virtual`, `explicit`, `inline`, `override`, `= 0`, `= delete` ou `= default` quando aplicável.
- Os tipos aninhados aparecem com seu nome qualificado (`Externo::Interno`). Os tipos e funções de um namespace anônimo aparecem como `(anônimo)::nome` e só são visíveis dentro do seu arquivo.
