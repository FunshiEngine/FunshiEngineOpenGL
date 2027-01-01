# Справочник API — UI

[Español](UI.md) · [English](UI.en.md) · [Português](UI.pt.md) · **Русский** · [Deutsch](UI.de.md) · [日本語](UI.ja.md)

Нативный игровой интерфейс (HUD) на чистой логике без графических зависимостей: типы виджетов, холст с компоновкой по якорям, компоновка и редактирование элементов Canvas и система взаимодействия с несколькими указателями. Также включает runtime, строящий холсты из интерфейсов, написанных на Kotlin.

Каждый файл `FunshiEngineGL/src/` приводится со своими классами, структурами, объединениями и перечислениями; под каждым типом — таблица со всеми его функциями-членами. Функции, не принадлежащие типу (свободные, уровня пространства имён или внутренние для файла), перечислены в конце каждого файла.

## [`UI/EdicionRectUI.h`](../../FunshiEngineGL/src/UI/EdicionRectUI.h)

### `struct MarcoPantallaUI`

Рамка, в которой отображается игровой экран внутри вида редактора: левый верхний угол (`x`, `y`) и масштаб от пикселей экрана к пикселям вида.

### `struct LadosAsaUI`

Границы, перемещаемые маркером изменения размера по каждой оси: -1 — начальная граница (левая или верхняя), 1 — конечная, 0 — никакая.

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `MarcoPantallaUI encuadrarPantalla(const RectUI & vista,float anchoPantalla,float altoPantalla,float margen)` | Возвращает наибольшую рамку, показывающую экран `anchoPantalla` на `altoPantalla` внутри представления с сохранением пропорций, по центру и с отступом `margen` пикселей вокруг; при неположительных размерах возвращает угол представления с масштабом 1. |
| `GeometriaUI moverRectUI(const GeometriaUI & inicial,float dx,float dy,float escala)` | Возвращает исходную геометрию с позицией, смещённой на `dx`, `dy` экранных пикселей, переведённых в опорные пиксели через масштаб; игнорирует неконечные дельты. |
| `GeometriaUI redimensionarRectUI(const GeometriaUI & inicial,const RectUI & rectInicial,LadosAsaUI lados,float dx,float dy,float escala,float minimo=1.0f)` | Возвращает геометрию, полученную перетаскиванием краёв маркера на `dx`, `dy` пикселей от начального состояния, удерживая противоположный край на месте и не давая стороне стать меньше `minimo` пикселей. |
| `GeometriaUI moverPivoteUI(const GeometriaUI & inicial,const RectUI & rectInicial,const RectUI & padre,float px,float py,float escala)` | Возвращает геометрию с опорной точкой, перенесённой в экранную точку (`px`, `py`) и ограниченной прямоугольником, и с позицией, скорректированной так, чтобы прямоугольник не сдвинулся. |

## [`UI/EdicionRectUI.cpp`](../../FunshiEngineGL/src/UI/EdicionRectUI.cpp)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `float valida(float escala)` | Возвращает полученный масштаб, если он конечен и положителен, иначе 1. |
| `float fraccion(float v)` | Возвращает значение, ограниченное диапазоном [0, 1], или 0, если оно не конечно. |
| `void redimensionarEje(float largoInicial,int lado,float delta,float escala,float minimo,float pivote,float * tamano,float * posicion)` | Применяет по одной оси перетаскивание края, указанного `lado` (-1 — начало, 1 — конец): прибавляет к размеру прирост в опорных пикселях, не опускаясь ниже минимума, и сдвигает позицию согласно опорной точке, чтобы противоположный край оставался на месте; ничего не делает, если `lado` равен 0 или дельта не конечна. |
| `void pivoteEje(float inicio,float largo,float padreInicio,float padreLargo,float anclaMin,float anclaMax,float punto,float escala,float * pivote,float * posicion)` | Вычисляет по одной оси опорную точку (ограниченную долю точки внутри прямоугольника) и позицию, которая сохраняет начало прямоугольника на месте при этой опорной точке и якорях родителя; ничего не делает, если длина равна 0 или точка не конечна. |

## [`UI/EntradaUI.h`](../../FunshiEngineGL/src/UI/EntradaUI.h)

### `struct PunteroUI`

Отдельный указатель (мышь или палец) в пикселях экрана: id, позиция, признак нажатия и признак нажатия в этом кадре.

### `struct EntradaUI`

Ввод указателей за кадр, используемый `SistemaUI`: позиция, удерживаемая левая кнопка и фронт щелчка единственного указателя, а также необязательный список одновременных указателей; если список не пуст, обрабатывается только список.

## [`UI/EstiloWidgetUI.h`](../../FunshiEngineGL/src/UI/EstiloWidgetUI.h)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `inline ColorUI fondoBoton(const WidgetUI & widget,bool sobre,bool pulsado)` | Возвращает цвет фона кнопки в зависимости от её состояния: приглушённый до 60 %, если она не интерактивна, `colorPulsado` или `colorSobre`, если используются цвета состояний, или цвет, осветлённый на 0.25, когда над ней находится мышь. |

## [`UI/KotlinUI/MotorInterfazKotlin.h`](../../FunshiEngineGL/src/UI/KotlinUI/MotorInterfazKotlin.h)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `bool sincronizarCapa(CapaInterfaz & capa,EstadoInterfazCompartido & estadoCompartido,float anchoPantalla,float altoPantalla)` | Для слоя типа Kotlin загружает или перезагружает экземпляр, если он не существует или изменился исходник, вызывает `sincronizarSiSucio` с размером экрана и общим состоянием в JSON, применяет возвращённые виджеты к нативному холсту слоя и собирает изменения состояния. Возвращает `false`, если слой не Kotlin, не загружается, выбрасывает исключение или движок не поддерживает JVM. |
| `bool despacharEvento(CapaInterfaz & capa,EstadoInterfazCompartido & estadoCompartido,const std::string & idWidget,const std::string & tipoEvento)` | Передаёт экземпляру Kotlin слоя событие `tipoEvento` виджета `idWidget` и собирает изменения состояния. Возвращает `true`, если интерфейс его обработал, и `false`, если экземпляра нет, id пуст, было выброшено исключение или нет поддержки JVM. |
| `void destruirInstancia(std::uint64_t handle)` | Освобождает ссылки JNI экземпляра с этим хэндлом и удаляет его из реестра; ничего не делает при хэндле 0, неизвестном хэндле или без поддержки JVM. |
| `void limpiarTodas()` | Освобождает все зарегистрированные экземпляры Kotlin UI и очищает реестр. |

## [`UI/KotlinUI/MotorInterfazKotlin.cpp`](../../FunshiEngineGL/src/UI/KotlinUI/MotorInterfazKotlin.cpp)

### `struct MotorInterfazKotlin::(анонимное)::InstanciaKotlinUI`

Загруженный в JVM экземпляр Kotlin-интерфейса: глобальные ссылки на объект, его загрузчик и его класс, id методов `sincronizarSiSucio`, `despacharEvento` и `extraerCambiosEstadoJson`, а также путь, дата изменения и имя класса исходника.

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `bool aplicarJsonWidgetsALienzo(const std::string & jsonWidgets,LienzoUI & lienzo)` | Разбирает JSON-массив виджетов (id, тип от 0 до 3, якорь, позиция, размер, цвета, текст, текстура, разрешённая относительно ассетов, размер текста, видимость, выравнивание и перенос строк) и заменяет ими холст. Возвращает `false`, если JSON не является массивом или не может быть разобран. |
| `std::unordered_map<std::uint64_t,InstanciaKotlinUI> & instancias()` | Возвращает статическую карту экземпляров Kotlin UI, проиндексированных по handle. |
| `std::atomic<std::uint64_t> & siguienteHandle()` | Возвращает статический атомарный счётчик handle-ов экземпляров, начинающийся с 1. |
| `std::string mtimeDe(const std::string & ruta)` | Возвращает в виде текста дату последнего изменения файла или пустую строку, если её не удаётся прочитать. |
| `std::string leerLog(const std::string & ruta)` | Возвращает всё содержимое указанного текстового файла. |
| `void liberarInstanciaInterna(InstanciaKotlinUI & inst)` | Удаляет глобальные ссылки JNI на объект, загрузчик и класс экземпляра, если есть окружение JNI, и оставляет экземпляр пустым. |
| `bool compilarYCargarInterfaz(CapaInterfaz & capa)` | Компилирует с помощью `kotlinc` файл Kotlin слоя, если его `.class` отсутствует или старше исходника, запускает JVM, загружает класс через `Cargador`, проверяет, что он наследует `InterfazKotlin`, создаёт его экземпляр и регистрирует его с новым хэндлом (уничтожая предыдущий экземпляр слоя). Возвращает `false` и оставляет причину в `errorKotlinRuntime` при любой проблеме. |
| `void drenarCambiosEstado(JNIEnv * env,const InstanciaKotlinUI & inst,EstadoInterfazCompartido & estado)` | Вызывает `extraerCambiosEstadoJson` экземпляра и, если он возвращает текст, применяет его к общему состоянию; отбрасывает исключения Java. |

## [`UI/LayoutCanvas.h`](../../FunshiEngineGL/src/UI/LayoutCanvas.h)

### `struct GeometriaUI`

Геометрия элемента Canvas относительно прямоугольника его родителя: минимальный и максимальный якоря (доли от 0 до 1), опорная точка, позиция опорной точки и размер в пикселях опорного разрешения; при различающихся якорях по оси элемент растягивается, а размер добавляется к участку.

### `enum ModoEscaladoUI`

Способ, которым Canvas адаптирует своё опорное разрешение к экрану: `PixelesConstantes` (фиксированный коэффициент) или `EscalarConPantalla` (следует за размером экрана).

### `struct EscaladoCanvas`

Параметры масштабирования Canvas: режим, опорное разрешение (по умолчанию 1920x1080), смешивание между следованием ширине или высоте и фиксированный коэффициент.

| Функция | Описание |
|---|---|
| `float factor(float anchoPantalla,float altoPantalla) const` | Возвращает коэффициент, преобразующий эталонные пиксели в экранные: фиксированный коэффициент в постоянном режиме или логарифмическую интерполяцию согласно `mezcla` между отношениями ширины и высоты к эталону. Возвращает 1 при недопустимых значениях. |

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `RectUI resolverRectUI(const GeometriaUI & geometria,const RectUI & padre,float escala)` | Возвращает экранный прямоугольник элемента внутри `padre`, преобразуя опорные пиксели с помощью `escala` (1, если он не положителен или не конечен); ширина и высота никогда не бывают отрицательными. |

## [`UI/LayoutCanvas.cpp`](../../FunshiEngineGL/src/UI/LayoutCanvas.cpp)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `float finito(float v,float porDefecto)` | Возвращает `v`, если это конечное число; если это NaN или бесконечность, возвращает `porDefecto`. |
| `float fraccion(float v)` | Возвращает `v`, ограниченное интервалом [0, 1]; неконечные значения принимаются за 0. |
| `void resolverEje(float padreInicio,float padreLargo,float anclaMin,float anclaMax,float pivote,float posicion,float tamano,float escala,float * inicio,float * largo)` | Вычисляет по одной оси начало и длину элемента: длина — это отрезок между якорями плюс масштабированный размер (никогда не отрицательная), а начало — опорная точка pivot на этом отрезке плюс масштабированная позиция минус доля pivot от длины. |

## [`UI/LienzoUI.h`](../../FunshiEngineGL/src/UI/LienzoUI.h)

### `class LienzoUI`

Холст нативного игрового интерфейса: упорядоченный список `WidgetUI` (последний отрисовывается сверху) и вычисленные для каждого экранные прямоугольники. Пересчитывает раскладку только при изменении размера экрана или списка, который имеет номер ревизии.

| Функция | Описание |
|---|---|
| `static RectUI colocar(AnclaUI ancla,const Vec2UI & desplazamiento,const Vec2UI & tamano,float anchoPantalla,float altoPantalla)` | Возвращает прямоугольник виджета: точка привязки — это доля экрана, соответствующая якорю, к ней прибавляется смещение, и виджет выравнивается вычитанием той же доли его размера. |
| `std::vector<WidgetUI> & widgets()` | Возвращает список виджетов с доступом на запись; изменения через этот доступ не увеличивают ревизию. |
| `const std::vector<WidgetUI> & widgets() const` | Возвращает список виджетов только для чтения. |
| `std::size_t agregar(WidgetUI widget)` | Добавляет виджет в конец списка, увеличивает ревизию и возвращает его индекс. |
| `bool quitar(std::size_t indice)` | Удаляет виджет с этим индексом и увеличивает ревизию. Возвращает `false`, если индекса нет. |
| `bool mover(std::size_t desde,std::size_t hasta)` | Перемещает виджет из `desde` в позицию `hasta` в порядке наложения и увеличивает ревизию. Возвращает `false`, если какого-либо индекса нет, и `true` без изменений, если они равны. |
| `bool actualizar(std::size_t indice,const WidgetUI & widget)` | Заменяет виджет по индексу и увеличивает ревизию. Возвращает `false`, если индекс не существует. |
| `std::size_t indiceDe(const std::string & id) const` | Возвращает индекс первого виджета с этим id или `kNoEncontrado`, если id пуст или не существует. |
| `bool existe(const std::string & id) const` | Возвращает `true`, если есть виджет с этим id. |
| `std::string textoDe(const std::string & id) const` | Возвращает копию текста виджета с этим id или пустую строку, если он не существует. |
| `bool visibleDe(const std::string & id) const` | Возвращает `true`, если виджет с этим id существует и видим. |
| `const std::vector<RectUI> & layout(float anchoPantalla,float altoPantalla)` | Вычисляет с помощью `colocar` прямоугольник каждого виджета для заданного экрана и возвращает их в порядке списка; повторно использует предыдущий результат, если ни размер, ни ревизия не изменились. |
| `const std::vector<RectUI> & rectangulos() const` | Возвращает прямоугольники последней вычисленной раскладки без пересчёта. |
| `std::size_t revision() const` | Возвращает номер ревизии списка, который меняется при каждом изменении, внесённом методами холста. |

## [`UI/LienzoUI.cpp`](../../FunshiEngineGL/src/UI/LienzoUI.cpp)

### `struct (анонимное)::AnclajeUI`

Горизонтальная и вертикальная доли экрана, соответствующие `AnclaUI`, используемые также как точка виджета, выравниваемая с якорем.

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `AnclajeUI anclajeDe(AnclaUI ancla)` | Возвращает доли (0, 0.5 или 1 по каждой оси), соответствующие каждой из девяти позиций `AnclaUI`; при неизвестном значении возвращает (0, 0). |

## [`UI/SistemaUI.h`](../../FunshiEngineGL/src/UI/SistemaUI.h)

### `class SistemaUI`

Состояние взаимодействия виджетов `LienzoUI` в каждом кадре: над каким виджетом находится указатель, какой нажат или получил щелчок, а также значения слайдеров, флажков и раскрывающихся списков. Поддерживает несколько одновременных указателей, сообщает, какие указатели перекрыл, чтобы передать остальные нижним слоям, и не зависит от OpenGL и ImGui.

| Функция | Описание |
|---|---|
| `void actualizar(const LienzoUI & lienzo,const EntradaUI & entrada)` | Сбрасывает состояние каждого виджета по значениям холста и обрабатывает каждый указатель (или единственный указатель): сохраняет захват перетаскиваемого слайдера, отдаёт приоритет списку открытого раскрывающегося списка и выполняет hit-test сверху вниз, обновляя подсветку, нажатие, щелчок, значение слайдера, флажок и открытие раскрывающихся списков. Раскладка холста должна быть вычислена. |
| `bool valorCambio(const std::string & id) const` | Возвращает `true`, если значение элемента управления с этим id изменилось в результате взаимодействия в этом кадре. |
| `float valorActual(const std::string & id,float porDefecto=0.0f) const` | Возвращает текущее значение элемента управления с этим id или `porDefecto`, если он не существует. |
| `bool marcadoActual(const std::string & id,bool porDefecto=false) const` | Возвращает, отмечен ли флажок с этим id, или `porDefecto`, если его нет. |
| `int indiceSeleccionadoActual(const std::string & id,int porDefecto=0) const` | Возвращает выбранный индекс выпадающего списка с этим id или `porDefecto`, если его нет. |
| `bool desplegableAbierto(const std::string & id) const` | Возвращает `true`, если выпадающий список с этим id открыт. |
| `bool desplegableAbiertoIndice(std::size_t indice) const` | Возвращает `true`, если выпадающий список с индексом открыт; `false`, если индекса не существует. |
| `int opcionSobreIndice(std::size_t indice) const` | Возвращает индекс пункта под указателем в выпадающем списке с этим индексом или -1, если такого нет или индекса нет. |
| `float valorDeslizadorIndice(std::size_t indice,float respaldo) const` | Возвращает значение ползунка по индексу или `respaldo`, если индекс не существует. |
| `bool marcadoCasillaIndice(std::size_t indice,bool respaldo) const` | Возвращает, отмечен ли флажок с этим индексом, или `respaldo`, если индекса нет. |
| `int seleccionDesplegableIndice(std::size_t indice,int respaldo) const` | Возвращает выбранный индекс выпадающего списка по индексу или `respaldo`, если индекс не существует. |
| `bool estaSobre(const std::string & id) const` | Возвращает `true`, если указатель находится над виджетом с этим id. |
| `bool sobreIndice(std::size_t indice) const` | Возвращает `true`, если указатель находится над виджетом с этим индексом; `false`, если индекс не существует. |
| `bool estaPulsado(const std::string & id) const` | Возвращает `true`, если виджет с этим id удерживается нажатым. |
| `bool pulsadoIndice(std::size_t indice) const` | Возвращает `true`, если виджет с этим индексом удерживается нажатым; `false`, если индекса нет. |
| `bool hayAlgunPulsado() const` | Возвращает `true`, если какой-либо виджет холста удерживается указателем. |
| `bool fuePulsado(const std::string & id) const` | Возвращает `true`, если виджет с этим id получил щелчок в текущем кадре. |
| `bool hayInteractivoSobre() const` | Возвращает `true`, если какой-либо указатель находится над интерактивным виджетом. |
| `bool ratonTapado() const` | Возвращает `true`, если какой-либо указатель находится над интерактивным виджетом или над виджетом, блокирующим мышь, так что игре не следует использовать этот щелчок. |
| `const std::string & interactivoSobre() const` | Возвращает id первого интерактивного виджета, над которым находится указатель, или пустую строку, если такого нет. |
| `std::string idPulsado() const` | Возвращает id первого виджета, получившего щелчок в текущем кадре, или пустую строку, если такого нет. |
| `std::vector<std::string> idsPulsados() const` | Возвращает id всех виджетов, получивших щелчок в текущем кадре. |
| `EntradaUI filtrarNoTapados(const EntradaUI & entrada) const` | Возвращает копию ввода без указателей, которые эта система перекрыла при последнем `actualizar`; при единственном указателе возвращает ввод вне экрана и без нажатия, если он был перекрыт, или ввод без изменений, если нет. |
| `void limpiarClics()` | Сбрасывает во всех виджетах фронты щелчка и изменения значения текущего кадра. |
| `std::size_t indiceDeEstado(const std::string & id) const` | Возвращает позицию виджета с этим id по id последнего `actualizar` или `LienzoUI::kNoEncontrado`, если id пуст или не существует. |

### `struct SistemaUI::Estado`

Состояние взаимодействия виджета в той же позиции, что и в списке холста: подсветка, нажатие, щелчок и изменение значения в кадре, значение, отметка, выбранный индекс, признак открытого раскрывающегося списка и вариант под указателем.

## [`UI/SistemaUI.cpp`](../../FunshiEngineGL/src/UI/SistemaUI.cpp)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `float cuantizarValor(float valor,float vmin,float vmax,float paso)` | Ограничивает значение диапазоном [`vmin`, `vmax`] (меняя их местами, если они перепутаны) и, если `paso` положителен, округляет его до ближайшего кратного шага, отсчитывая от минимума. |
| `float altoItemDesplegable(const RectUI & rect)` | Возвращает высоту каждого варианта раскрывающегося списка: высоту виджета с минимумом 24 пикселя. |
| `RectUI rectOpcionDesplegable(const RectUI & rect,std::size_t idx)` | Возвращает прямоугольник пункта `idx` в списке выпадающего меню, расположенного под виджетом. |

## [`UI/TiposUI.h`](../../FunshiEngineGL/src/UI/TiposUI.h)

### `enum TipoWidgetUI`

Тип виджета нативного HUD с сериализуемым числовым значением: `Panel`, `Etiqueta`, `Imagen`, `Boton`, `Deslizador`, `Casilla` и `Desplegable`.

### `enum AnclaUI`

Точка экрана, к которой привязывается виджет, из девяти позиций (три строки на три столбца, от `ArribaIzquierda` до `AbajoDerecha`), с сериализуемым числовым значением.

### `enum AlineacionTextoUI`

Горизонтальное выравнивание текста внутри виджета: `Izquierda`, `Centro` или `Derecha`.

### `struct Vec2UI`

Двухкомпонентный вектор в пикселях, используемый модулем нативного интерфейса.

### `struct ColorUI`

Цвет RGBA с компонентами от 0 до 1 (по умолчанию непрозрачный белый).

### `struct RectUI`

Прямоугольник в пикселях экрана, задаваемый левым верхним углом, шириной и высотой.

| Функция | Описание |
|---|---|
| `bool contiene(float px,float py) const` | Возвращает `true`, если точка находится внутри прямоугольника, включая границы. |

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `inline bool widgetEsInteractivo(TipoWidgetUI tipo)` | Возвращает `true` для типов, принимающих щелчок или перетаскивание: `Boton`, `Deslizador`, `Casilla` и `Desplegable`. |

## [`UI/WidgetUI.h`](../../FunshiEngineGL/src/UI/WidgetUI.h)

### `struct WidgetUI`

Плоские данные виджета HUD, которые сериализуются и отрисовываются: id для скриптов, тип, якорь, смещение и размер, цвета, текст и его формат, текстура, видимость, блокировка мыши и интерактивность, цвета состояний и собственные поля слайдера, флажка и раскрывающегося списка.
