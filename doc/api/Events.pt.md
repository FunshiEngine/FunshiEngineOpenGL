# Referência da API — Events

[Español](Events.md) · [English](Events.en.md) · **Português** · [Русский](Events.ru.md) · [Deutsch](Events.de.md) · [日本語](Events.ja.md)

Buses de eventos publicação/assinatura do motor. `EventBus` difunde eventos de cena (criação, exclusão, troca de pai e seleção de objetos, alterações de componentes) identificados por handles de runtime, e `EditorEventBus` difunde eventos entre janelas da GUI do editor sem que elas se conheçam. Ambos entregam cada evento de forma síncrona a uma cópia dos assinantes ativos e limitam a reentrada a uma profundidade máxima.

Cada arquivo de `FunshiEngineGL/src/` aparece com suas classes, structs, uniões e enums; abaixo de cada tipo, uma tabela com todas as suas funções membro. As funções que não pertencem a um tipo (livres, de um namespace ou internas do arquivo) são listadas no final de cada arquivo.

## [`Events/EditorEventBus.h`](../../FunshiEngineGL/src/Events/EditorEventBus.h)

### `enum EditorEventType`

Tipo de um `EditorEvent`: indica o que mudou na GUI do editor, por exemplo visibilidade de janelas (`VentanaEstadoCambio`), aparência, câmera ativa, idioma, sensibilidade do mouse e de movimento, volume, escala da interface, atalhos de teclado, arquivos movidos ou renomeados (`ArchivosReubicados`), restauração da configuração e abertura de arquivos no editor de texto, de animações ou de sprites.

### `struct EditorEvent`

Mensagem que circula pelo `EditorEventBus`. Leva o `EditorEventType` e um conjunto de campos de carga útil (nome e visibilidade da janela, idioma, escala, caminho, sensibilidades, volume, handles de câmera e objeto, perfil de `Apariencia`, mapa e perfis de atalhos, caminhos anterior e novo); cada tipo usa apenas os campos que lhe correspondem e o restante fica com seu valor padrão.

### `class EditorEventBus`

Bus de publicação/inscrição da GUI do editor para `EditorEvent`. As janelas se inscrevem com um callback e recebem um token para cancelar a inscrição; `publish` entrega o evento de forma síncrona aos inscritos ativos e descarta emissões aninhadas além de `kMaxProfundidadEmision` (16). Seu dono é `GUIManager`.

| Função | Descrição |
|---|---|
| `EditorEventBus() = default` | Construtor padrão: bus sem inscritos e com o próximo token em 1. |
| `~EditorEventBus() = default` | Destrutor padrão. |
| `EditorEventBus(const EditorEventBus &) = delete` | Construtor de cópia excluído: `EditorEventBus` não pode ser copiado. |
| `EditorEventBus & operator =(const EditorEventBus &) = delete` | Operador de atribuição por cópia excluído: `EditorEventBus` não pode ser copiado. |
| `std::size_t subscribe(Callback callback)` | Registra `callback` como assinante ativo e retorna um token único e crescente para usar com `unsubscribe`. |
| `void unsubscribe(std::size_t token)` | Marca como inativa a inscrição do `token` e a remove do registro; se o token não existir, não faz nada. Uma inscrição cancelada durante uma emissão não recebe o evento em emissão naquele momento. |
| `void publish(const EditorEvent & event)` | Entrega `event` de forma síncrona a todos os inscritos ativos, percorrendo uma cópia da lista para tolerar inscrições e cancelamentos a partir dos callbacks. Se a profundidade de emissões aninhadas atingir `kMaxProfundidadEmision`, descarta o evento. |

### `struct EditorEventBus::Entrada`

Registro interno de uma inscrição de `EditorEventBus`: o callback e uma flag `activa`, que é desligada ao cancelar a inscrição.

## [`Events/EditorEventBus.cpp`](../../FunshiEngineGL/src/Events/EditorEventBus.cpp)

### `struct (anônimo)::GuardProfundidadEditor`

Guarda RAII interna de `EditorEventBus::publish` que incrementa o contador de profundidade de emissão ao ser construída e o decrementa ao ser destruída.

| Função | Descrição |
|---|---|
| `explicit GuardProfundidadEditor(int & c)` | Guarda a referência ao contador de profundidade e incrementa seu valor. |
| `~GuardProfundidadEditor()` | Decrementa o contador de profundidade referenciado. |

## [`Events/EventBus.h`](../../FunshiEngineGL/src/Events/EventBus.h)

### `enum SceneEventType`

Tipo de um `SceneEvent`: `ObjectCreated`, `ObjectDeleted`, `ObjectReparented`, `ComponentChanged`, `SceneCleared`, `ObjectSelected` e `ComponentStructureChanged`.

### `struct SceneEvent`

Evento de cena publicado no `EventBus`. Identifica o objeto afetado e um objeto relacionado por meio de `ObjetoHandle` de runtime, sem ponteiros brutos, e inclui uma cópia do ID persistente do objeto (`objectId`, -1 se não se aplica).

### `class EventBus`

Bus de publicação/inscrição de eventos de cena (`SceneEvent`). Os inscritos se registram com um callback e recebem um token para cancelar a inscrição; `publish` entrega o evento de forma síncrona aos inscritos ativos e descarta emissões aninhadas além de `kMaxProfundidadEmision` (16).

| Função | Descrição |
|---|---|
| `EventBus() = default` | Construtor padrão: bus sem inscritos e com o próximo token em 1. |
| `~EventBus() = default` | Destrutor padrão. |
| `EventBus(const EventBus &) = delete` | Construtor de cópia excluído: `EventBus` não pode ser copiado. |
| `EventBus & operator =(const EventBus &) = delete` | Operador de atribuição por cópia excluído: `EventBus` não pode ser copiado. |
| `std::size_t subscribe(Callback callback)` | Registra `callback` como assinante ativo e retorna um token único e crescente para usar com `unsubscribe`. |
| `void unsubscribe(std::size_t token)` | Marca como inativa a inscrição do `token` e a remove do registro; se o token não existir, não faz nada. Uma inscrição cancelada durante uma emissão não recebe o evento em emissão naquele momento. |
| `void publish(const SceneEvent & event)` | Entrega `event` de forma síncrona a todos os inscritos ativos, percorrendo uma cópia da lista para tolerar inscrições e cancelamentos a partir dos callbacks. Se a profundidade de emissões aninhadas atingir `kMaxProfundidadEmision`, descarta o evento. |

### `struct EventBus::Entrada`

Registro interno de uma inscrição de `EventBus`: o callback e uma flag `activa`, que é desligada ao cancelar a inscrição.

## [`Events/EventBus.cpp`](../../FunshiEngineGL/src/Events/EventBus.cpp)

### `struct (anônimo)::GuardProfundidad`

Guarda RAII interna de `EventBus::publish` que incrementa o contador de profundidade de emissão ao ser construída e o decrementa ao ser destruída.

| Função | Descrição |
|---|---|
| `explicit GuardProfundidad(int & c)` | Guarda a referência ao contador de profundidade e incrementa seu valor. |
| `~GuardProfundidad()` | Decrementa o contador de profundidade referenciado. |
