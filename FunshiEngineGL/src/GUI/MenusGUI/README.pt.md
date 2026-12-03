# Pacote MenuGUI — Interface inicial (menu) do motor

[Español](README.md) · [English](README.en.md) · **Português** · [Русский](README.ru.md) · [Deutsch](README.de.md) · [日本語](README.ja.md)

Pacote que modulariza o menu inicial do motor com uma arquitetura sólida,
seguindo boas práticas de design de software: **separação de
responsabilidades** (SRP), **baixo acoplamento** entre camadas, **alta coesão**
dentro de cada classe, **inversão de dependências** (DIP) e **aberto/fechado**
(OCP) para adicionar telas sem reescrever lógica.

> Originalmente ele só reorganizava o menu anterior; a **Fase 3** trouxe
> funcionalidade real ao pacote: tradução ao vivo dos rótulos, observer de
> mudanças (publicação no bus) e restauração da configuração. O modelo continua
> puro e testável (sem ImGui/GLFW).

## Arquivos do pacote

| Arquivo | Camada | Responsabilidade (SRP) |
|---|---|---|
| `MenuModel.h` | **Modelo / lógica pura** | Estado e navegação entre vistas + dados de configuração (nome do projeto, idioma). **Sem ImGui nem GLFW** → testável e reutilizável. |
| `MenuView.h/.cpp` | **Vista / apresentação** | Desenho ImGui. Só lê o modelo e devolve as ações (MVP). Não decide lógica nem possui dados de domínio. |
| `StartMenuPresenter.h` | **Apresentador / ponte** | Traduz o modelo em "menu aberto/fechado" para o resto do motor e sincroniza mudanças externas de volta. Não desenha. |
| `MenuGUI.h/.cpp` | **Fachada** | Monta o pacote e expõe a interface pública estável. O resto do motor só conversa com ela. |
| `README.md` | Documentação | Este arquivo: arquitetura, regras e guia de extensão. |

## Arquitetura e direção das dependências (uma só)

```
                 main.cpp (solo ve la fachada)
                        │  ConsultarMenu / SetMenuActivo
                        ▼
   ┌────────────── MenuGUI (fachada) ──────────────┐
   │  StartMenuPresenter ──► MenuModel ◄── MenuView│
   │  (puente motor)         (lógica)   (ImGui)    │
   └───────────────────────────────────────────────┘
```

- `MenuGUI` → `StartMenuPresenter` → `MenuModel` ← `MenuView`.
- O modelo **não sabe** que a vista existe (inversão de dependências: a
  lógica não depende da UI).
- A vista **não sabe** que o main existe (só conhece o modelo por ponteiro).
- O main **não conhece** as classes internas do pacote (a fachada as encapsula).

## Contrato de `MenuModel`

```cpp
enum class Vista { Principal, Opciones, ConfigProyecto, Ninguna };

void mostrarMenu();        // abre el menú (Vista::Principal)
void iniciarEstudio();     // cierra el menú (Vista::Ninguna)
void abrirOpciones();
void abrirConfigProyecto();
void volver();             // de Opciones/ConfigProyecto → Principal

bool estaVisible() const noexcept;
Vista getVista() const noexcept;
// datos: nombreProyecto (get/set), idioma (get/set), idiomas (get),
// sensibilidadCamara (get/set, multiplicador del mouse look en Opciones),
// traducir(Texto::Nombre) (texto de Localizacion/Textos.inc en el idioma activo),
// setOnCampoCambio(observer) y restablecerConfiguracion() (reset de opciones)
```

Todas as transições são atribuições triviais do enum `vista`.

## Telas (comportamento mantido)

| Vista | Conteúdo |
|---|---|
| `Principal` | Botões centralizados: "Iniciar estúdio", "Configurar projeto" (rótulo com o nome atual), "Opções" (rótulo com o idioma atual), "Sair". |
| `Opciones` | Título "Opções", seletor de idioma (`BeginCombo` sobre as opções do modelo) e slider de sensibilidade da câmera, "Voltar". |
| `ConfigProyecto` | Título "Configurar projeto", `InputText` do nome do projeto (buffer de 128 na vista), "Voltar". |
| `Ninguna` | Menu oculto → o editor roda (equivale a "Iniciar estúdio"). |

## Opções do menu (vista Opções) — efeito ao vivo e persistência

| Opção | Efeito imediato | Persistência | Canal / teste |
|---|---|---|---|
| **Idioma** (`setIdioma`) | Os rótulos do menu são traduzidos na hora (`MenuModel::traducir`) | Config **geral** na mudança (`guardarGeneral`) | `IdiomaCambio`; `menu-tests` (tradução) |
| **Sensibilidade da câmera** (`setSensibilidadCamara`) | Aplicada à cena ao soltar o slider (mouse look) | Config **geral** na mudança | `SensibilidadCambio`; `eventbus-tests` |
| **Aparência** | Estilo ImGui completo (tema, destaque RGB em todos os papéis, cinzas azulados de fábrica para cinza neutro), fundo e grade do viewport na hora | Config **geral** na mudança | `AparienciaCambio`; `eventbus-tests` e `tema-tests` (cobertura do destaque) |
| **Restaurar aparência** | Volta o perfil aos valores de fábrica | Config **geral** | Evento `AparienciaCambio` com o perfil padrão; `menu-tests` |
| **Restaurar configurações** | Volta idioma/sensibilidade/aparência aos de fábrica + estado do projeto (janelas, gizmo, câmera) | Geral + projeto na hora | `ReiniciarConfiguracion`; `menu-tests` (reset) e `EditorConfigTests` (`restablecer`) |

Regras do fluxo:
- Toda mutação do modelo (vista ou fachada) notifica `MenuModel::Campo`;
  a fachada traduz o campo em um evento do bus (`MenuGUI::publicarCambio`) e
  o **main** aplica na cena e persiste. A vista não conhece o bus.
- O **nome do projeto** é mantido no reset: ele define a pasta/projeto
  (`src<Nome>` + `Memory`) e um reset não deve trocar de projeto.
- Textos: nenhum está escrito nas vistas; eles vêm de `Localizacion/Textos.inc`
  (um bloco por idioma, posição `numeroIdioma * N + texto`). A lista de
  idiomas do combo também vem de lá. Veja "Textos e idiomas" em
  `doc/PROJECT_STRUCTURE.pt.md`.
- Persistência: `apariencia`, `idioma` (código `es`/`en`/...), `sensibilidadCamara` ficam na config
  **geral**; `estadoVentanas`, `gizmoOperacion`, `camaraActivaId` na do
  **projeto** (veja `EditorConfig`).

## Integração com `main.cpp`

O `main` não olha mais estados internos das classes GUI: só conversa com a
fachada `MenuGUI`.

```cpp
MenuGUI menu(window);          // ensamblado por inyección de la ventana

// en el bucle principal:
const bool menuAbierto = menu.ConsultarMenu();
if (menuAbierto) {
    menu.SetMenuActivo(true);
    menu.ConsultarCierre();    // "Iniciar Estudio" → cierra (consumo único)
} else {
    menu.SetMenuActivo(false); // mantiene el modelo en Ninguna
}
```

A máquina de estados (`src/States/ApplicationStateMachine.h`, `MainMenu`/
`Editing`) continua disponível como a **fonte da verdade** da transição;
a fachada só informa o estado do menu.

## Regras de extensão (guia para o futuro)

1. **Nova tela**: (a) novo valor em `MenuModel::Vista`, (b) método de
   transição no modelo, (c) novo caso no `switch` de `MenuView::contentGUI`
   + método de render. OCP: a lógica existente não é reescrita.
2. **Nova fonte de dados** (p. ex. caminho do projeto): propriedade em
   `MenuModel` + acessores + sincronização a partir do `StartMenuPresenter`
   (nunca a partir da vista).
3. **`MenuModel` deve continuar livre de ImGui/GLFW** — é o que mantém a
   lógica testável e a UI substituível.
4. A vista pode assumir ImGui (é responsabilidade dela), mas não deve importar
   cabeçalhos do motor fora do pacote.
5. Mudanças externas no estado do menu (abertura/fechamento, dados) entram pela
   `MenuGUI` (fachada), nunca alterando as classes internas diretamente.
