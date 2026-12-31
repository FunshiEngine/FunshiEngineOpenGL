# Справочник API — Comandos

[Español](Comandos.md) · [English](Comandos.en.md) · [Português](Comandos.pt.md) · **Русский** · [Deutsch](Comandos.de.md) · [日本語](Comandos.ja.md)

Система отмены и повтора редактора на основе паттерна Command. `IComando` определяет операцию, `GestorComandos` хранит истории, а `ComandoAgrupado` объединяет несколько команд; реализации охватывают объекты, компоненты, трансформации, ландшафт, тайлмапы и свойства сцены и ссылаются на объекты по id.

Каждый файл `FunshiEngineGL/src/` приводится со своими классами, структурами, объединениями и перечислениями; под каждым типом — таблица со всеми его функциями-членами. Функции, не принадлежащие типу (свободные, уровня пространства имён или внутренние для файла), перечислены в конце каждого файла.

## [`Comandos/ComandoAgrupado.h`](../../FunshiEngineGL/src/Comandos/ComandoAgrupado.h)

### `class ComandoAgrupado`

Составная команда, объединяющая несколько `IComando` и обрабатывающая их как одну операцию истории: `ejecutar` применяет их по порядку, а `deshacer` откатывает в обратном порядке.

| Функция | Описание |
|---|---|
| `explicit ComandoAgrupado(std::string descripcion)` | Создаёт пустую группу с указанным описанием. |
| `void agregar(std::unique_ptr<IComando> comando)` | Добавляет команду в конец группы, принимая владение ею; нулевые указатели игнорируются. |
| `bool vacio() const` | Возвращает `true`, если группа не содержит команд. |
| `std::size_t cantidad() const` | Возвращает количество команд в группе. |
| `void ejecutar() override` | Выполняет все команды группы в порядке их добавления. |
| `void deshacer() override` | Отменяет все команды группы в обратном порядке. |
| `std::string descripcion() const override` | Возвращает описание, заданное при создании группы. |

## [`Comandos/Componentes/AgregarComponenteComando.h`](../../FunshiEngineGL/src/Comandos/Componentes/AgregarComponenteComando.h)

### `class AgregarComponenteComando`

Отменяемая команда, добавляющая компонент к объекту сцены через `EditorController`. Хранит компонент, пока он не добавлен, и забирает его обратно при отмене; идентифицирует объект по id.

| Функция | Описание |
|---|---|
| `AgregarComponenteComando(EditorController * ec,GameObject * obj,std::unique_ptr<Component> comp,SceneRegistry * sr)` | Принимает владение компонентом и сохраняет id и имя целевого объекта и простое имя типа компонента; пока не добавляет его. |
| `~AgregarComponenteComando() override = default` | Деструктор по умолчанию; освобождает компонент, если команда всё ещё владеет им. |
| `void ejecutar() override` | Ищет объект по id и добавляет ему компонент с помощью `EditorController::addComponent` (который также регистрирует его в физике, если требуется), запоминая, был ли он добавлен, и его указатель. Ничего не делает, если отсутствуют редактор, реестр, объект или компонент. |
| `void deshacer() override` | Если компонент был добавлен, находит его в объекте (по указателю или, если так не найден, по имени типа) и извлекает его с помощью `EditorController::extraerComponente`, возвращая себе владение им. |
| `std::string descripcion() const override` | Возвращает текст "Agregar componente: <componente> a <objeto>". |

## [`Comandos/Componentes/AjustarPropiedadesEscenaComando.h`](../../FunshiEngineGL/src/Comandos/Componentes/AjustarPropiedadesEscenaComando.h)

### `class AjustarPropiedadesEscenaComando`

Отменяемая команда, изменяющая свойства сцены (фоновое освещение, туман, гравитация и 2D-фон), редактируемые в инспекторе. Хранит полное предыдущее и последующее состояние и ищет корневой компонент при каждом применении.

| Функция | Описание |
|---|---|
| `AjustarPropiedadesEscenaComando(EditorController * editor,const funshi::escena::PropiedadesEscena & antes,const funshi::escena::PropiedadesEscena & despues)` | Сохраняет редактор и копии свойств сцены до и после изменения. |
| `void ejecutar() override` | Применяет свойства, получившиеся после изменения. |
| `void deshacer() override` | Применяет свойства, бывшие до изменения. |
| `std::string descripcion() const override` | Возвращает локализованный текст компонента свойств сцены. |
| `void aplicar(const funshi::escena::PropiedadesEscena & datos)` | Получает компонент `PropiedadesEscena` корня текущей сцены редактора и устанавливает ему указанные данные; ничего не делает, если нет редактора или компонента. |

## [`Comandos/Componentes/AjustarRectUIComando.h`](../../FunshiEngineGL/src/Comandos/Componentes/AjustarRectUIComando.h)

### `class AjustarRectUIComando`

Отменяемая команда, изменяющая `RectTransformUI` элемента Canvas, настроенный мышью в окне сцены. Хранит полные значения до и после, а выполнение восстанавливает новое значение.

| Функция | Описание |
|---|---|
| `AjustarRectUIComando(SceneRegistry * registro,int idObjeto,const funshi::escena::RectTransformUI & antes,const funshi::escena::RectTransformUI & despues)` | Сохраняет реестр, id объекта и предыдущий и последующий прямоугольники. |
| `void ejecutar() override` | Применяет прямоугольник, получившийся после изменения. |
| `void deshacer() override` | Применяет прямоугольник, бывший до изменения. |
| `std::string descripcion() const override` | Возвращает "Ajustar el rectangulo de interfaz del objeto <id>". |
| `void poner(const funshi::escena::RectTransformUI & valor)` | Ищет объект по id и, если у него есть `RectTransformUI`, задаёт ему указанные данные; ничего не делает, если отсутствует реестр, объект или компонент. |

## [`Comandos/Componentes/AjustarVariableComando.h`](../../FunshiEngineGL/src/Comandos/Componentes/AjustarVariableComando.h)

### `class AjustarVariableComando`

Отменяемая команда, изменяющая переменную компонента объекта с помощью внедрённых функций чтения и записи, работающих с текстом. Захватывает предыдущее значение при создании и сохраняет ошибку последней записи.

| Функция | Описание |
|---|---|
| `AjustarVariableComando(EditorController * ec,SceneRegistry * sr,int idObjeto,std::string nombreComponente,std::string nombreVariable,Lector lector,Escritor escritor,std::string valorNuevo)` | Сохраняет ссылки, имена, функции доступа и новое значение и с помощью функции чтения считывает текущее значение переменной как предыдущее, если объект (id 0 — корень сцены) и компонент существуют. |
| `~AjustarVariableComando() override = default` | Деструктор по умолчанию. |
| `void ejecutar() override` | Записывает новое значение в переменную. |
| `void deshacer() override` | Записывает предыдущее значение, захваченное при создании команды. |
| `std::string descripcion() const override` | Возвращает "Ajustar <variable> de <componente> en el objeto <id>". |
| `const std::string & valorAnterior() const` | Возвращает значение, которое переменная имела до изменения, в виде текста. |
| `const std::string & ultimoError() const` | Возвращает сообщение об ошибке последней записи; пустое, если запись была принята. |
| `void escribir(const std::string & valor)` | Очищает последнюю ошибку, ищет объект и компонент по имени и записывает значение с помощью писателя; если тот его отклоняет, сохраняет причину в последней ошибке. |

## [`Comandos/Componentes/QuitarComponenteComando.h`](../../FunshiEngineGL/src/Comandos/Componentes/QuitarComponenteComando.h)

### `class QuitarComponenteComando`

Отменяемая команда, удаляющая компонент (по имени) из объекта через `EditorController` и сохраняющая извлечённый компонент для повторной вставки при отмене.

| Функция | Описание |
|---|---|
| `QuitarComponenteComando(EditorController * ec,GameObject * obj,const std::string & nombreComp,SceneRegistry * sr)` | Сохраняет редактор, реестр, имя компонента и id и имя объекта; пока ничего не удаляет. |
| `~QuitarComponenteComando() override = default` | Деструктор по умолчанию; освобождает извлечённый компонент, если команда владеет им. |
| `void ejecutar() override` | Ищет компонент по имени в объекте и извлекает его с помощью `EditorController::extraerComponente`, который также снимает его с регистрации в физике; ничего не делает, если уже есть извлечённый компонент или не хватает данных. |
| `void deshacer() override` | Повторно вставляет в объект извлечённый компонент с помощью `EditorController::addComponent`. |
| `std::string descripcion() const override` | Возвращает "Quitar componente: <componente> de <objeto>". |

## [`Comandos/GestorComandos.h`](../../FunshiEngineGL/src/Comandos/GestorComandos.h)

### `class GestorComandos`

История отмены и повтора редактора на основе `IComando`. Ведёт два стека с ограничением по умолчанию в 50 команд, выполняет или регистрирует команды и позволяет извлечь последнюю команду или отбросить помещённые в стек после метки.

| Функция | Описание |
|---|---|
| `GestorComandos() = default` | Конструктор по умолчанию: пустые истории и ограничение в 50 команд. |
| `~GestorComandos() = default` | Деструктор по умолчанию; освобождает команды обоих стеков. |
| `void ejecutar(std::unique_ptr<IComando> comando)` | Выполняет команду, помещает её в историю отмены (отбрасывая самую старую при превышении лимита) и очищает историю повтора. |
| `std::string deshacer()` | Отменяет последнюю команду и перемещает её в стек повтора. Возвращает её описание или пустую строку, если отменять было нечего. |
| `std::string rehacer()` | Повторно выполняет последнюю отменённую команду и переносит её в стек отмены. Возвращает её описание или пустую строку, если повторять было нечего. |
| `void registrar(std::unique_ptr<IComando> comando)` | Помещает в стек команду, эффект которой уже применён, не выполняя её, соблюдая лимит и очищая историю повтора; игнорирует нулевые указатели. |
| `const IComando * ultimo() const` | Возвращает последнюю команду стека отмены или `nullptr`, если он пуст. |
| `std::unique_ptr<IComando> extraerUltimo()` | Извлекает и возвращает последнюю команду из стека отмены, не отменяя её, или `nullptr`, если стек пуст. |
| `bool puedeDeshacer() const` | Возвращает `true`, если есть команды для отмены. |
| `bool puedeRehacer() const` | Возвращает `true`, если есть команды для повтора. |
| `size_t cantidadDeshacer() const` | Возвращает количество команд в стеке отмены. |
| `void limpiar()` | Очищает оба стека истории. |
| `void descartarHastaMarca(size_t cantidadPrevia,const IComando * ultimoPrevio)` | Усекает стек отмены до размера `cantidadPrevia` (и очищает стек повтора), если команда в этой позиции по-прежнему `ultimoPrevio`; если отметка равна 0 или не совпадает, очищает оба стека. |
| `size_t getMaxHistorial() const` | Возвращает предел количества команд в истории отмены. |
| `void setMaxHistorial(size_t max)` | Устанавливает лимит команд истории отмены; применяется при следующих вставках. |

## [`Comandos/IComando.h`](../../FunshiEngineGL/src/Comandos/IComando.h)

### `class IComando`

Интерфейс отменяемых операций редактора (паттерн Command): каждая реализация умеет выполняться, отменяться и описывать себя. Используется `GestorComandos` и `ComandoAgrupado`.

| Функция | Описание |
|---|---|
| `virtual ~IComando() = default` | Виртуальный деструктор по умолчанию. |
| `virtual void ejecutar() = 0` | Применяет действие команды. |
| `virtual void deshacer() = 0` | Отменяет действие команды. |
| `virtual std::string descripcion() const = 0` | Возвращает читаемый текст, описывающий команду. |

## [`Comandos/Objetos/BorrarObjetoComando.h`](../../FunshiEngineGL/src/Comandos/Objetos/BorrarObjetoComando.h)

### `class BorrarObjetoComando`

Отменяемая команда, удаляющая объект и его поддерево через `EditorController`. Вместо уничтожения сохраняет извлечённые объекты, чтобы восстановить их под исходным родителем при отмене.

| Функция | Описание |
|---|---|
| `BorrarObjetoComando(EditorController * ec,GameObject * obj,SceneRegistry * sr)` | Сохраняет редактор, реестр и id, имя и id родителя удаляемого объекта. |
| `~BorrarObjetoComando() override = default` | Деструктор по умолчанию; освобождает извлечённые объекты, которые хранит команда. |
| `void ejecutar() override` | Ищет объект по id, обновляет id его родителя и извлекает его поддерево с помощью `EditorController::extraerSubarbol` (который снимает с регистрации физические тела и очищает выделение), сохраняя его для отмены. |
| `void deshacer() override` | Восстанавливает извлечённое поддерево под исходным родителем (найденным по id) с помощью `EditorController::restaurarSubarbol`. |
| `std::string descripcion() const override` | Возвращает "Borrar objeto: <nombre>". |

## [`Comandos/Objetos/CrearObjetoComando.h`](../../FunshiEngineGL/src/Comandos/Objetos/CrearObjetoComando.h)

### `class CrearObjetoComando`

Отменяемая команда, вставляющая в сцену объект, уже созданный фабрикой. Хранит родителя по id и разрешает его при каждом выполнении; при отмене извлекает созданное поддерево и сохраняет его для повтора.

| Функция | Описание |
|---|---|
| `GameObject * resolverPadre() const` | Возвращает родительский объект, найденный по id, или корень сцены, если он не существует; `nullptr`, если реестра нет. |
| `CrearObjetoComando(EditorController * ec,SceneRegistry * sr,std::unique_ptr<GameObject> o,GameObject * p=nullptr)` | Принимает владение объектом, сохраняет id родителя (0 — корень, если не указан) и имя объекта или имя его типа, если имени нет. |
| `~CrearObjetoComando() override = default` | Деструктор по умолчанию; освобождает объект или поддерево, которые хранит команда. |
| `void ejecutar() override` | При первом выполнении вставляет объект с помощью `EditorController::createGameObject` под разрешённого родителя; при повторе восстанавливает сохранённое поддерево. В обоих случаях регистрирует id созданного объекта. |
| `void deshacer() override` | Извлекает из сцены поддерево созданного объекта, сохраняет его для повтора и устанавливает id созданного объекта в -1. |
| `std::string descripcion() const override` | Возвращает "Crear objeto: <nombre>". |
| `int idCreado() const` | Возвращает id объекта, созданного при последнем выполнении, или -1, если выполнения ещё не было или оно отменено. |

## [`Comandos/Objetos/DuplicarObjetoComando.h`](../../FunshiEngineGL/src/Comandos/Objetos/DuplicarObjetoComando.h)

### `class DuplicarObjetoComando`

Отменяемая команда, дублирующая объект с его поддеревом через `EditorController`, который регистрирует клонированные тела и публикует события. Хранит только id: отмена удаляет копии, а повтор снова дублирует оригинал.

| Функция | Описание |
|---|---|
| `DuplicarObjetoComando(EditorController * ec,GameObject * obj,GameObject * padre,SceneRegistry * sr)` | Сохраняет редактор, реестр, id и имя исходного объекта и id родителя копии. |
| `~DuplicarObjetoComando() override = default` | Деструктор по умолчанию. |
| `void ejecutar() override` | Дублирует оригинал под указанным родителем с помощью `EditorController::duplicarObjeto` и рекурсивно обходит копию, чтобы зарегистрировать id всех созданных объектов. |
| `void deshacer() override` | Удаляет с помощью `EditorController::deleteGameObject` в обратном порядке созданные объекты, которые всё ещё существуют, и очищает список id. |
| `std::string descripcion() const override` | Возвращает "Duplicar objeto: <nombre>". |

## [`Comandos/Objetos/EstablecerTagComando.h`](../../FunshiEngineGL/src/Comandos/Objetos/EstablecerTagComando.h)

### `class EstablecerTagComando`

Отменяемая команда, устанавливающая метку (tag) объекта и восстанавливающая предыдущую при отмене.

| Функция | Описание |
|---|---|
| `EstablecerTagComando(EditorController * ec,SceneRegistry * sr,GameObject * obj,std::string nuevaEtiqueta)` | Сохраняет новый тег, а также id, имя и текущий тег объекта. |
| `~EstablecerTagComando() override = default` | Деструктор по умолчанию. |
| `void ejecutar() override` | Ищет объект по id и назначает ему новый тег. |
| `void deshacer() override` | Ищет объект по id и восстанавливает его предыдущий тег. |
| `std::string descripcion() const override` | Возвращает "Etiquetar <objeto> como <etiqueta>". |

## [`Comandos/Objetos/LimpiarEscenaComando.h`](../../FunshiEngineGL/src/Comandos/Objetos/LimpiarEscenaComando.h)

### `class LimpiarEscenaComando`

Отменяемая команда, очищающая сцену путём извлечения каждого поддерева, являющегося прямым потомком корня, кроме того, которое содержит первую игровую камеру. Хранит поддеревья по порядку и позицию камеры, чтобы при отмене восстановить иерархию в том же виде.

| Функция | Описание |
|---|---|
| `LimpiarEscenaComando(EditorController * ec,SceneRegistry * sr)` | Сохраняет редактор и реестр; пока ничего не извлекает. |
| `~LimpiarEscenaComando() override = default` | Деструктор по умолчанию; освобождает извлечённые поддеревья, которые хранит команда. |
| `void ejecutar() override` | Находит прямой дочерний элемент корня, содержащий первый объект с `CameraComponent`, и сохраняет его, запоминая его позицию; извлекает с помощью `EditorController::extraerSubarbol` все остальные прямые дочерние элементы корня и сохраняет их поддеревья по порядку. |
| `void deshacer() override` | Временно извлекает сохранённое поддерево камеры и восстанавливает под корнем все сохранённые поддеревья, повторно вставляя поддерево камеры в исходную позицию. |
| `std::string descripcion() const override` | Возвращает локализованный текст действия очистки сцены. |

## [`Comandos/Objetos/ReparentarComando.h`](../../FunshiEngineGL/src/Comandos/Objetos/ReparentarComando.h)

### `class ReparentarComando`

Отменяемая команда, изменяющая родителя объекта в иерархии через `EditorController::reparentGameObject` и хранящая id предыдущего и нового родителя.

| Функция | Описание |
|---|---|
| `ReparentarComando(EditorController * ec,GameObject * obj,GameObject * nuevoPadre,SceneRegistry * sr)` | Сохраняет id и имя объекта, id его текущего родителя и id нового родителя. |
| `~ReparentarComando() override = default` | Деструктор по умолчанию. |
| `void ejecutar() override` | Ищет объект и нового родителя по id и перемещает объект под него с помощью `EditorController::reparentGameObject`, который обновляет физическое тело, сохраняя позу; ничего не делает, если какой-либо из них не существует. |
| `void deshacer() override` | Ищет объект и предыдущего родителя по id и снова помещает объект под этого родителя; ничего не делает, если какой-либо из них не существует. |
| `std::string descripcion() const override` | Возвращает "Reparentar: <nombre>". |

## [`Comandos/Terreno/CapasTerrenoComando.h`](../../FunshiEngineGL/src/Comandos/Terreno/CapasTerrenoComando.h)

### `class CapasTerrenoComando`

Отменяемая команда, регистрирующая в истории добавление или удаление слоя раскраски `Terreno`. Хранит предыдущий и последующий `EstadoCapasTerreno`; создаётся с уже применённым изменением, поэтому её первое выполнение ничего не делает.

| Функция | Описание |
|---|---|
| `CapasTerrenoComando(SceneRegistry * escena,int idObjeto,EstadoCapasTerreno antes,EstadoCapasTerreno despues,std::string descripcion)` | Сохраняет реестр, id объекта, предыдущее и последующее состояния слоёв и описание, помечая изменение как уже применённое. |
| `void ejecutar() override` | При первом выполнении только снимает отметку уже применённого изменения; при последующих (повтор) восстанавливает в `Terreno` последующее состояние слоёв. |
| `void deshacer() override` | Восстанавливает в `Terreno` предыдущее состояние слоёв. |
| `std::string descripcion() const override` | Возвращает описание, полученное при создании команды. |
| `Terreno * terreno() const` | Возвращает компонент `Terreno` объекта, найденного по id, или `nullptr`, если объект или компонент не существуют. |

## [`Comandos/Terreno/PincelTerrenoComando.h`](../../FunshiEngineGL/src/Comandos/Terreno/PincelTerrenoComando.h)

### `class PincelTerrenoComando`

Отменяемая команда, представляющая полный мазок кисти по `Terreno` как `ParcheTerreno`. Мазок уже применён во время рисования: первое выполнение ничего не делает, повтор записывает последующее состояние, а отмена — предыдущее.

| Функция | Описание |
|---|---|
| `PincelTerrenoComando(SceneRegistry * escena,int idObjeto,ParcheTerreno parche)` | Сохраняет реестр, id объекта и `ParcheTerreno` мазка, помечая мазок как уже применённый. |
| `void ejecutar() override` | При первом выполнении только снимает отметку уже применённого штриха; при последующих применяет `ParcheTerreno` с состоянием после штриха. |
| `void deshacer() override` | Применяет `ParcheTerreno` с состоянием, предшествовавшим штриху. |
| `std::string descripcion() const override` | Возвращает "Pincel de terreno (<n> KB)" с размером `ParcheTerreno` в килобайтах. |
| `class:Terreno * terreno() const` | Возвращает компонент `Terreno` объекта, найденного по id, или `nullptr`, если он не существует. |

## [`Comandos/Terreno/ResolucionTerrenoComando.h`](../../FunshiEngineGL/src/Comandos/Terreno/ResolucionTerrenoComando.h)

### `class ResolucionTerrenoComando`

Отменяемая команда, регистрирующая изменение количества вершин `Terreno` и хранящая полные данные ландшафта до и после передискретизации. Создаётся с уже применённым изменением, поэтому её первое выполнение ничего не делает.

| Функция | Описание |
|---|---|
| `ResolucionTerrenoComando(SceneRegistry * escena,int idObjeto,Datos antes,Datos despues,std::string descripcion)` | Сохраняет реестр, id объекта, предыдущие и последующие данные ландшафта (совместно используемые) и описание, помечая изменение как уже применённое. |
| `void ejecutar() override` | При первом выполнении только снимает отметку уже применённого изменения; при последующих восстанавливает в `Terreno` последующие данные. |
| `void deshacer() override` | Восстанавливает в `Terreno` данные, предшествовавшие изменению разрешения. |
| `std::string descripcion() const override` | Возвращает описание, полученное при создании команды. |
| `Terreno * terreno() const` | Возвращает компонент `Terreno` объекта, найденного по id, или `nullptr`, если он не существует. |

## [`Comandos/Tilemap/PintarTilesComando.h`](../../FunshiEngineGL/src/Comandos/Tilemap/PintarTilesComando.h)

### `class PintarTilesComando`

Отменяемая команда, представляющая мазок рисования тайлов в виде списка изменённых ячеек (`CambioTile`) `Tilemap`. Выполнение повторно применяет новые значения, а отмена возвращает каждой ячейке предыдущее значение.

| Функция | Описание |
|---|---|
| `PintarTilesComando(SceneRegistry * escena,int idObjeto,std::vector<CambioTile> cambios)` | Сохраняет реестр, id объекта и список изменений ячеек. |
| `void ejecutar() override` | Повторно применяет к `Tilemap` новые значения каждой ячейки с помощью `PincelTilemap::rehacer`. |
| `void deshacer() override` | Возвращает каждую ячейку `Tilemap` к её предыдущему значению с помощью `PincelTilemap::deshacer`. |
| `std::string descripcion() const override` | Возвращает "Pintar tiles (<n> celdas)" с количеством изменений. |
| `class:Tilemap * tilemap() const` | Возвращает компонент `Tilemap` объекта, найденного по id, или `nullptr`, если он не существует. |

## [`Comandos/Transform/TransformComando.h`](../../FunshiEngineGL/src/Comandos/Transform/TransformComando.h)

### `class TransformComando`

Отменяемая команда, изменяющая позицию, поворот (угол и ось) и масштаб `Transform` объекта. Захватывает предыдущее состояние при создании и получает новое через `setNuevoEstado`.

| Функция | Описание |
|---|---|
| `TransformComando(EditorController * ec,GameObject * obj,SceneRegistry * sr)` | Сохраняет id и имя объекта и копирует текущие перенос, поворот и масштаб его `Transform` как предыдущее состояние. |
| `~TransformComando() override = default` | Деструктор по умолчанию. |
| `void setNuevoEstado(float px,float py,float pz,float angle,float rx,float ry,float rz,float sx,float sy,float sz)` | Сохраняет новые позицию, угол и ось вращения и масштаб и помечает новое состояние как доступное. |
| `void ejecutar() override` | Применяет к `Transform` объекта новые позицию, вращение и масштаб; ничего не делает, если `setNuevoEstado` не вызывался или объект не существует. |
| `void deshacer() override` | Восстанавливает в `Transform` объекта предыдущие позицию, вращение и масштаб. |
| `std::string descripcion() const override` | Возвращает "Transformar: <nombre>". |
