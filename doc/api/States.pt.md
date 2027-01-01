# Referência da API — States

[Español](States.md) · [English](States.en.md) · **Português** · [Русский](States.ru.md) · [Deutsch](States.de.md) · [日本語](States.ja.md)

Estado global da aplicação e regras de transição entre o menu inicial, o editor e a simulação. `ApplicationStateMachine` armazena o estado atual e `OrquestadorEstadoGUI` aplica as regras das teclas Escape, F5, F6 e F7 e dos botões de simulação, sem depender do ImGui nem do OpenGL.

Cada arquivo de `FunshiEngineGL/src/` aparece com suas classes, structs, uniões e enums; abaixo de cada tipo, uma tabela com todas as suas funções membro. As funções que não pertencem a um tipo (livres, de um namespace ou internas do arquivo) são listadas no final de cada arquivo.

## [`States/ApplicationStateMachine.h`](../../FunshiEngineGL/src/States/ApplicationStateMachine.h)

### `enum ApplicationState`

Estado do aplicativo: `MainMenu` (menu inicial), `Editing` (editor), `Debugging` (simulação editável), `Playing` (simulação em modo jogo) e `Exiting` (encerramento).

### `class ApplicationStateMachine`

Máquina de estados mínima do aplicativo: guarda o `ApplicationState` atual, que começa em `MainMenu`, e permite consultá-lo e alterá-lo sem validar transições. As regras de transição são aplicadas por `OrquestadorEstadoGUI`.

| Função | Descrição |
|---|---|
| `ApplicationState getState() const` | Retorna o estado atual. |
| `bool is(ApplicationState value) const` | Retorna `true` se o estado atual for `value`. |
| `void transitionTo(ApplicationState value)` | Altera o estado atual para `value` sem validar a transição. |

## [`States/OrquestadorEstadoGUI.h`](../../FunshiEngineGL/src/States/OrquestadorEstadoGUI.h)

### `class OrquestadorEstadoGUI`

Orquestrador de estado da GUI: aplica sobre uma `ApplicationStateMachine` não proprietária as regras que decidem se o menu inicial ou o editor é exibido e como a simulação é iniciada, pausada, reiniciada e parada. Expõe consultas por frame e solicitações de consumo único (reset, ocultar e mostrar o editor) lidas pelo loop principal; não depende de ImGui nem de OpenGL.

| Função | Descrição |
|---|---|
| `explicit OrquestadorEstadoGUI(ApplicationStateMachine * maquina)` | Guarda o ponteiro não proprietário para a máquina de estados, que não deve ser nulo (verificado com `assert`); todas as solicitações e a pausa começam desligadas. |
| `void manejarTeclaEscape()` | Aplica a tecla Escape: em `Editing`, volta para `MainMenu` e cancela a solicitação de mostrar o editor; durante a simulação e no menu, não faz nada. |
| `bool iniciarEstudio()` | Passa de `MainMenu` para `Editing`. Retorna `true` se houve transição e `false` se o estado atual não era o menu inicial. |
| `void manejarTeclaSimulacion(TeclaSimulacion tecla)` | Aplica a ação `tecla` de acordo com o estado: `Depuracion` e `Juego` a partir de `Editing` passam para `Debugging` ou `Playing`, removem a pausa e solicitam ocultar o editor; `Pausa` alterna a pausa e `Reset` marca uma solicitação de reinício somente durante a simulação; `Stop` volta para `Editing` e solicita mostrar o editor. |
| `void alternarSimulacion()` | Para a simulação se ela estiver em andamento ou, caso contrário, inicia a simulação no modo depuração. |
| `void iniciarJuego()` | Inicia a simulação em modo jogo (`Playing`) se o estado atual for `Editing`. |
| `void solicitarReset()` | Marca uma solicitação de reinício da cena se houver uma simulação em andamento. |
| `bool consumirSolicitudReset()` | Retorna se havia uma solicitação de reinício não consumida e a limpa. |
| `bool consumirSolicitudOcultarEditor()` | Retorna se havia uma solicitação não consumida de ocultar os painéis do editor (ao iniciar a simulação) e a limpa. |
| `bool consumirSolicitudMostrarEditor()` | Retorna se havia uma solicitação não consumida de mostrar a interface do editor (ao parar a simulação) e a limpa. |
| `bool menuDebeEstarVisible() const` | Retorna `true` se o estado atual for `MainMenu`. |
| `bool escenaDebeCorrer() const` | Retorna `true` em qualquer estado diferente de `MainMenu`. |
| `bool cerrarMenuPendiente() const` | Retorna sempre `false`: a transição de `iniciarEstudio` é imediata e não deixa solicitações de fechamento do menu sem aplicar. |
| `bool enSimulacion() const` | Retorna `true` se o estado for `Debugging` ou `Playing`. |
| `bool enDepuracion() const` | Retorna `true` se o estado for `Debugging`. |
| `bool enModoJuego() const` | Retorna `true` se o estado for `Playing`. |
| `bool simulacionPausada() const` | Retorna se a simulação se encontra pausada. |
| `bool dentroDelEditor() const` | Retorna `true` se o estado for `Editing`, `Debugging` ou `Playing`, ou seja, qualquer um exceto o menu inicial e o encerramento. |
| `ApplicationState getEstado() const` | Retorna o estado atual da máquina de estados. |

### `enum OrquestadorEstadoGUI::TeclaSimulacion`

Ação de simulação solicitada: `Ninguna`, `Depuracion` (F5, simulação editável; `Play` é um alias), `Juego` (simulação sem edição), `Pausa` (F6), `Reset` (restaurar a cena ao início da simulação) e `Stop` (F7, voltar ao editor).
