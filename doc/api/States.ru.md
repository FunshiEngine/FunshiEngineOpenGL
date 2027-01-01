# Справочник API — States

[Español](States.md) · [English](States.en.md) · [Português](States.pt.md) · **Русский** · [Deutsch](States.de.md) · [日本語](States.ja.md)

Глобальное состояние приложения и правила перехода между стартовым меню, редактором и симуляцией. `ApplicationStateMachine` хранит текущее состояние, а `OrquestadorEstadoGUI` применяет правила клавиш Escape, F5, F6 и F7 и кнопок симуляции, не завися от ImGui и OpenGL.

Каждый файл `FunshiEngineGL/src/` приводится со своими классами, структурами, объединениями и перечислениями; под каждым типом — таблица со всеми его функциями-членами. Функции, не принадлежащие типу (свободные, уровня пространства имён или внутренние для файла), перечислены в конце каждого файла.

## [`States/ApplicationStateMachine.h`](../../FunshiEngineGL/src/States/ApplicationStateMachine.h)

### `enum ApplicationState`

Состояние приложения: `MainMenu` (стартовое меню), `Editing` (редактор), `Debugging` (редактируемая симуляция), `Playing` (симуляция в игровом режиме) и `Exiting` (завершение).

### `class ApplicationStateMachine`

Минимальная машина состояний приложения: хранит текущее `ApplicationState`, начинающееся с `MainMenu`, и позволяет запрашивать и изменять его без проверки переходов. Правила переходов применяет `OrquestadorEstadoGUI`.

| Функция | Описание |
|---|---|
| `ApplicationState getState() const` | Возвращает текущее состояние. |
| `bool is(ApplicationState value) const` | Возвращает `true`, если текущее состояние равно `value`. |
| `void transitionTo(ApplicationState value)` | Изменяет текущее состояние на `value` без проверки перехода. |

## [`States/OrquestadorEstadoGUI.h`](../../FunshiEngineGL/src/States/OrquestadorEstadoGUI.h)

### `class OrquestadorEstadoGUI`

Оркестратор состояния GUI: применяет к невладеющей `ApplicationStateMachine` правила, определяющие, показывается ли стартовое меню или редактор и как запускается, приостанавливается, перезапускается и останавливается симуляция. Предоставляет покадровые запросы и одноразовые заявки (сброс, скрытие и показ редактора), которые читает главный цикл; не зависит от ImGui и OpenGL.

| Функция | Описание |
|---|---|
| `explicit OrquestadorEstadoGUI(ApplicationStateMachine * maquina)` | Сохраняет невладеющий указатель на машину состояний, который не должен быть null (проверяется через `assert`); все заявки и пауза изначально выключены. |
| `void manejarTeclaEscape()` | Применяет клавишу Escape: в `Editing` возвращается в `MainMenu` и отменяет запрос на показ редактора; во время симуляции и в меню ничего не делает. |
| `bool iniciarEstudio()` | Переходит из `MainMenu` в `Editing`. Возвращает `true`, если переход произошёл, и `false`, если текущее состояние не было стартовым меню. |
| `void manejarTeclaSimulacion(TeclaSimulacion tecla)` | Применяет действие `tecla` в зависимости от состояния: `Depuracion` и `Juego` из `Editing` переходят в `Debugging` или `Playing`, снимают паузу и запрашивают скрытие редактора; `Pausa` переключает паузу, а `Reset` помечает запрос на перезапуск только во время симуляции; `Stop` возвращает в `Editing` и запрашивает показ редактора. |
| `void alternarSimulacion()` | Останавливает симуляцию, если она выполняется, а иначе запускает симуляцию в режиме отладки. |
| `void iniciarJuego()` | Запускает симуляцию в игровом режиме (`Playing`), если текущее состояние — `Editing`. |
| `void solicitarReset()` | Устанавливает запрос на перезапуск сцены, если выполняется симуляция. |
| `bool consumirSolicitudReset()` | Возвращает, был ли непотреблённый запрос на перезапуск, и сбрасывает его. |
| `bool consumirSolicitudOcultarEditor()` | Возвращает, был ли непотреблённый запрос на скрытие панелей редактора (при запуске симуляции), и сбрасывает его. |
| `bool consumirSolicitudMostrarEditor()` | Возвращает, был ли непотреблённый запрос на показ интерфейса редактора (при остановке симуляции), и сбрасывает его. |
| `bool menuDebeEstarVisible() const` | Возвращает `true`, если текущее состояние — `MainMenu`. |
| `bool escenaDebeCorrer() const` | Возвращает `true` в любом состоянии, отличном от `MainMenu`. |
| `bool cerrarMenuPendiente() const` | Всегда возвращает `false`: переход `iniciarEstudio` выполняется немедленно и не оставляет неприменённых запросов на закрытие меню. |
| `bool enSimulacion() const` | Возвращает `true`, если состояние — `Debugging` или `Playing`. |
| `bool enDepuracion() const` | Возвращает `true`, если состояние — `Debugging`. |
| `bool enModoJuego() const` | Возвращает `true`, если состояние — `Playing`. |
| `bool simulacionPausada() const` | Возвращает, приостановлена ли симуляция. |
| `bool dentroDelEditor() const` | Возвращает `true`, если состояние — `Editing`, `Debugging` или `Playing`, то есть любое, кроме стартового меню и закрытия. |
| `ApplicationState getEstado() const` | Возвращает текущее состояние конечного автомата. |

### `enum OrquestadorEstadoGUI::TeclaSimulacion`

Запрошенное действие симуляции: `Ninguna`, `Depuracion` (F5, редактируемая симуляция; `Play` — псевдоним), `Juego` (симуляция без редактирования), `Pausa` (F6), `Reset` (восстановить сцену на момент начала симуляции) и `Stop` (F7, вернуться в редактор).
