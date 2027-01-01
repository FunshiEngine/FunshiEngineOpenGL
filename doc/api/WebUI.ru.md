# Справочник API — WebUI

[Español](WebUI.md) · [English](WebUI.en.md) · [Português](WebUI.pt.md) · **Русский** · [Deutsch](WebUI.de.md) · [日本語](WebUI.ja.md)

Подсистема HTML-интерфейсов, встроенных в игру. `WebUIRuntime` диспетчеризует вызовы к `IWebUIBackend` (CEF, WebView Android или нулевой), `VistasWebUI` управляет жизненным циклом представлений сцены, а `EstadoInterfaces` обменивается со страницами состоянием и JSON-выводом.

Каждый файл `FunshiEngineGL/src/` приводится со своими классами, структурами, объединениями и перечислениями; под каждым типом — таблица со всеми его функциями-членами. Функции, не принадлежащие типу (свободные, уровня пространства имён или внутренние для файла), перечислены в конце каждого файла.

## [`WebUI/BackendAndroidWebView.h`](../../FunshiEngineGL/src/WebUI/BackendAndroidWebView.h)

### `class BackendAndroidWebView`

Реализация `IWebUIBackend` для Android поверх системного `android.webkit.WebView` через JNI-мост с activity; WebView отображается как нативный оверлей без текстуры OpenGL. Хранит для каждого представления путь, последнее переданное состояние, вывод, полученный из JavaScript, и размер; также компилируется на настольных платформах с эмулированным мостом.

| Функция | Описание |
|---|---|
| `const char * nombre() const override` | Возвращает имя бэкенда: `android_webview`. |
| `int ejecutarSubproceso(int argc,char ** argv) override` | Возвращает -1: WebView в Android не перезапускает подпроцессы. |
| `bool inicializar(int argc,char ** argv) override` | Помечает бэкенд как инициализированный и возвращает `true`. |
| `void bombear() override` | Ничего не делает: сообщения WebView обрабатываются главным циклом Android. |
| `bool cargar(VistaWebUI & vista,const std::string & rutaHtml,int ancho,int alto,std::string & error) override` | Регистрирует новое представление с внутренним handle, путём к HTML и размером и оставляет `VistaWebUI` загруженным. Возвращает `false` с причиной в `error`, если путь пуст или размер не положителен. |
| `void redimensionar(VistaWebUI & vista,int ancho,int alto) override` | Обновляет сохранённый размер представления и размер `VistaWebUI`; игнорирует неположительные размеры и неизвестные представления. |
| `void actualizar(VistaWebUI & vista,float deltaTime) override` | Ничего не делает. |
| `void establecerEstado(VistaWebUI & vista,const std::string & jsonEstado) override` | Сохраняет JSON состояния как последнее состояние, переданное представлению. |
| `std::string leerSalida(VistaWebUI & vista) override` | Возвращает и очищает вывод, полученный из JavaScript для представления, или пустую строку, если его нет или представление не существует. |
| `std::uint64_t render(VistaWebUI & vista) override` | Возвращает handle текстуры, который уже есть у представления, ничего не загружая: WebView рисуется как нативное наложение. |
| `void ratonMover(VistaWebUI & vista,int x,int y) override` | Ничего не делает: ввод получает нативный WebView. |
| `void ratonBoton(VistaWebUI & vista,BotonRatonWebUI boton,bool abajo) override` | Ничего не делает: ввод получает нативный WebView. |
| `void ratonRueda(VistaWebUI & vista,float delta) override` | Ничего не делает: ввод получает нативный WebView. |
| `void tecla(VistaWebUI & vista,int codigo,bool abajo,bool repetir) override` | Ничего не делает: ввод получает нативный WebView. |
| `void foco(VistaWebUI & vista,bool activo) override` | Ничего не делает. |
| `void descargar(VistaWebUI & vista) override` | Удаляет внутреннее состояние представления и сбрасывает его в пустой `VistaWebUI`. |
| `void apagar() override` | Удаляет все зарегистрированные представления и помечает бэкенд как неинициализированный. |
| `void registrarSalidaDesdeJni(void * handleInterno,const std::string & json)` | Сохраняет JSON из `FunshiUI.salida`, полученный через JNI, как вывод представления с этим внутренним handle, если оно существует. |

### `struct BackendAndroidWebView::EstadoVista`

Внутреннее состояние представления Android WebView: путь к HTML, последнее переданное JSON-состояние, полученный JSON-вывод и размер.

## [`WebUI/BackendCef.h`](../../FunshiEngineGL/src/WebUI/BackendCef.h)

### `class BackendCefWebUI`

Реализация `IWebUIBackend` поверх CEF (Chromium Embedded Framework) с закадровыми браузерами: каждое представление получает свой кадр BGRA, который преобразуется в RGBA и загружается в текстуру графического бэкенда. Цикл сообщений CEF прокачивается из главного потока, состояние и вывод обмениваются с `window.FunshiUI` через JavaScript, а заголовки CEF скрыты за pimpl.

| Функция | Описание |
|---|---|
| `BackendCefWebUI()` | Создаёт бэкенд без внутреннего состояния. |
| `int ejecutarSubproceso(int argc,char ** argv) override` | Выполняет `CefExecuteProcess` с аргументами процесса. Возвращает код завершения, если этот процесс является подпроцессом CEF, или -1, если это основной процесс. |
| `bool inicializar(int argc,char ** argv) override` | Инициализирует CEF один раз на процесс с внеэкранным рендерингом, внешним насосом сообщений, без песочницы и с журналированием только ошибок. Возвращает `true`, если CEF уже был или стал инициализирован, и `false`, если `CefInitialize` не удалось. |
| `void bombear() override` | Обрабатывает работу, поставленную в очередь цикла сообщений CEF, через `CefDoMessageLoopWork`, если CEF инициализирован. |
| `const char * nombre() const override` | Возвращает имя бэкенда: `cef`. |
| `bool cargar(VistaWebUI & vista,const std::string & rutaHtml,int ancho,int alto,std::string & error) override` | Создаёт внутреннее состояние и клиента представления и открывает закадровый браузер с частотой 60 кадров в секунду и URL `file://` HTML-файла, оставляя представление загруженным без текстуры. Возвращает `false` с причиной в `error`, если CEF не инициализирован, путь пуст или браузер не удалось создать. |
| `void redimensionar(VistaWebUI & vista,int ancho,int alto) override` | Обновляет внутренний размер (минимум 1) и размер представления и уведомляет браузер об изменении размера. |
| `void actualizar(VistaWebUI & vista,float deltaTime) override` | Выполняет в главном фрейме JavaScript, который выводит в консоль с префиксом-маркером сериализованный `FunshiUI.salida`, чтобы клиент перехватил его как вывод представления. |
| `void establecerEstado(VistaWebUI & vista,const std::string & jsonEstado) override` | Выполняет на странице `FunshiUI.actualizar(estado)` с полученным JSON, если функция существует; игнорирует пустые состояния или представления без браузера. |
| `std::string leerSalida(VistaWebUI & vista) override` | Возвращает последний захваченный вывод страницы или пустую строку, если представление не принадлежит этому бэкенду. |
| `std::uint64_t render(VistaWebUI & vista) override` | Если есть отрисованный кадр, преобразует его из BGRA в RGBA и создаёт или обновляет 2D-текстуру в активном графическом backend, обновляя текстуру и дескриптор ImGui представления. Возвращает handle текстуры или 0, если её ещё нет. |
| `void ratonMover(VistaWebUI & vista,int x,int y) override` | Сохраняет позицию мыши и отправляет браузеру событие перемещения. |
| `void ratonBoton(VistaWebUI & vista,BotonRatonWebUI boton,bool abajo) override` | Отправляет браузеру нажатие или отпускание указанной кнопки в последней позиции мыши. |
| `void ratonRueda(VistaWebUI & vista,float delta) override` | Отправляет браузеру вертикальную прокрутку колесом примерно на 53 пикселя на единицу `delta` в последней позиции мыши. |
| `void tecla(VistaWebUI & vista,int codigo,bool abajo,bool repetir) override` | Преобразует клавишу GLFW и отправляет браузеру `KEYDOWN` (плюс `CHAR` для печатаемых символов) при нажатии или `KEYUP` при отпускании, без модификаторов; игнорирует клавиши без преобразования. |
| `void foco(VistaWebUI & vista,bool activo) override` | Передаёт фокус браузеру представления или снимает его. |
| `void descargar(VistaWebUI & vista) override` | Отвязывает клиента, закрывает браузер, уничтожает текстуру в графическом бэкенде, освобождает внутреннее состояние и сбрасывает представление. |
| `void apagar() override` | Завершает CEF через `CefShutdown`, если он был инициализирован. |
| `BackendCefImpl * vistaDe(const VistaWebUI & vista) const` | Возвращает внутреннее состояние представления, если оно было создано этим backend (`cef`), иначе `nullptr`. |
| `~BackendCefWebUI()` | Освобождает внутреннее состояние backend. |

## [`WebUI/BackendCef.cpp`](../../FunshiEngineGL/src/WebUI/BackendCef.cpp)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `bool teclaDeGlfw(int codigo,int & windowsKey)` | Преобразует код клавиши GLFW в `windows_key_code` CEF (печатаемые ASCII с буквами в верхнем регистре, Enter, Tab, Backspace, Escape, Delete, стрелки, Home, End, PageUp и PageDown, F1–F12 и модификаторы). Возвращает `false`, если для клавиши нет преобразования. |
| `std::string urlDeArchivo(const std::string & ruta)` | Преобразует путь в абсолютный с прямыми косыми чертами и возвращает соответствующий URL `file://`, действительный для путей POSIX и Windows. |

## [`WebUI/BackendCefDetalle.h`](../../FunshiEngineGL/src/WebUI/BackendCefDetalle.h)

### `struct BackendCefImpl`

Внутреннее состояние представления CEF: браузер и клиент, размер, путь, признак завершения загрузки, buffer последнего кадра BGRA и его преобразования в RGBA с их размерами и флагами нового кадра, текстура графического бэкенда, последний вывод страницы и последняя позиция мыши.

### `class ClienteCef`

CEF-клиент представления, реализующий обработчики закадрового рендеринга, отображения, загрузки и жизненного цикла: копирует каждый отрисованный кадр в `BackendCefImpl`, перехватывает вывод страницы из консоли и регистрирует созданный браузер и окончание загрузки.

| Функция | Описание |
|---|---|
| `explicit ClienteCef(BackendCefImpl * dueno)` | Создаёт клиента, связанного с внутренним состоянием владеющего им представления. |
| `CefRefPtr<CefRenderHandler> GetRenderHandler() override` | Возвращает этот клиент как обработчик рендеринга. |
| `CefRefPtr<CefDisplayHandler> GetDisplayHandler() override` | Возвращает этот клиент как обработчик отображения. |
| `CefRefPtr<CefLoadHandler> GetLoadHandler() override` | Возвращает этот клиент как обработчик загрузки. |
| `CefRefPtr<CefLifeSpanHandler> GetLifeSpanHandler() override` | Возвращает этот клиент как обработчик жизненного цикла. |
| `void OnAfterCreated(CefRefPtr<CefBrowser> browser) override` | Сохраняет в состоянии представления только что созданный браузер. |
| `void GetViewRect(CefRefPtr<CefBrowser>,CefRect & rect) override` | Сообщает CEF прямоугольник представления с сохранённым размером (минимум 1x1). |
| `bool GetScreenInfo(CefRefPtr<CefBrowser>,CefScreenInfo & info) override` | Сообщает CEF экран с коэффициентом масштабирования 1 и размером представления; возвращает `true`. |
| `void OnPaint(CefRefPtr<CefBrowser>,PaintElementType type,const RectList &,const void * buffer,int width,int height) override` | Копирует BGRA-buffer основного представления в кадр внутреннего состояния с его размерами и помечает его как новый и отрисованный; игнорирует другие элементы и недействительные buffer. |
| `bool OnConsoleMessage(CefRefPtr<CefBrowser>,cef_log_severity_t,const CefString & message,const CefString &,int) override` | Если сообщение консоли начинается с префикса-маркера, сохраняет остаток как вывод представления; возвращает `true` для подавления сообщения (или `false`, если у клиента нет представления). |
| `void OnLoadingStateChange(CefRefPtr<CefBrowser>,bool isLoading,bool,bool) override` | Помечает представление как загруженное, когда браузер завершает загрузку. |

### `class AppCef`

Минимальное CEF-приложение без собственных обработчиков, передаваемое в `CefExecuteProcess` и `CefInitialize`.

| Функция | Описание |
|---|---|
| `AppCef() = default` | Конструктор по умолчанию. |

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `std::string directorioEjecutable(char ** argv)` | Возвращает абсолютный нормализованный каталог исполняемого файла на основе `argv[0]` или пустую строку, если он недоступен или возникает исключение. |

## [`WebUI/BackendNull.h`](../../FunshiEngineGL/src/WebUI/BackendNull.h)

### `class BackendNullWebUI`

Бэкенд веб-интерфейса без веб-движка с пустыми операциями: `cargar` оставляет представление загруженным, но без текстуры, а `render` возвращает 0, поэтому цикл представлений работает без CEF и GPU.

| Функция | Описание |
|---|---|
| `const char * nombre() const override` | Возвращает имя бэкенда: `null`. |
| `int ejecutarSubproceso(int,char **) override` | Возвращает -1: подпроцессов нет. |
| `bool inicializar(int,char **) override` | Ничего не запускает и возвращает `true`. |
| `void bombear() override` | Ничего не делает. |
| `void apagar() override` | Ничего не делает. |
| `bool cargar(VistaWebUI & vista,const std::string & rutaHtml,int ancho,int alto,std::string & error) override` | Заполняет представление путём, именем `null`, размером, без текстуры и дескриптора, помечает его загруженным, очищает ошибки и возвращает `true`. |
| `void redimensionar(VistaWebUI & vista,int ancho,int alto) override` | Обновляет ширину и высоту представления. |
| `void actualizar(VistaWebUI &,float) override` | Ничего не делает. |
| `void establecerEstado(VistaWebUI &,const std::string &) override` | Ничего не делает. |
| `std::string leerSalida(VistaWebUI &) override` | Всегда возвращает пустую строку. |
| `std::uint64_t render(VistaWebUI &) override` | Всегда возвращает 0 (без текстуры). |
| `void ratonMover(VistaWebUI &,int,int) override` | Ничего не делает. |
| `void ratonBoton(VistaWebUI &,BotonRatonWebUI,bool) override` | Ничего не делает. |
| `void ratonRueda(VistaWebUI &,float) override` | Ничего не делает. |
| `void tecla(VistaWebUI &,int,bool,bool) override` | Ничего не делает. |
| `void foco(VistaWebUI &,bool) override` | Ничего не делает. |
| `void descargar(VistaWebUI & vista) override` | Сбрасывает представление в пустой `VistaWebUI`. |

## [`WebUI/ColocacionInterfaz.h`](../../FunshiEngineGL/src/WebUI/ColocacionInterfaz.h)

### `struct RectInterfaz`

Прямоугольник в пикселях, в котором отрисовывается веб-интерфейс внутри своего контейнера: левый верхний угол, ширина и высота.

| Функция | Описание |
|---|---|
| `bool contiene(float px,float py) const` | Возвращает `true`, если точка находится внутри прямоугольника, включая левую и верхнюю границы и исключая правую и нижнюю. |

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `void fraccionAncla(AnclaInterfaz ancla,float & fx,float & fy)` | Записывает в `fx` и `fy` доли якоря (0 — слева или сверху, 0.5 — центр, 1 — справа или снизу) по его столбцу и строке; значение вне диапазона трактуется как центр. |
| `RectInterfaz calcular(AnclaInterfaz ancla,float desplazamientoX,float desplazamientoY,float anchoVista,float altoVista,float anchoContenedor,float altoContenedor)` | Возвращает прямоугольник представления внутри контейнера: свободное пространство, умноженное на доли якоря, плюс смещение в пикселях. |

## [`WebUI/EstadoInterfaces.h`](../../FunshiEngineGL/src/WebUI/EstadoInterfaces.h)

### `class EstadoInterfaces`

Состояние веб-интерфейсов сцены во время выполнения. Для каждого `InterfaceComponent` хранит JSON-дерево, которое движок передаёт странице (`FunshiUI.actualizar`), и дерево, которое возвращает страница (`FunshiUI.salida`), доступные по путям в стиле JSON Pointer; создаётся `GameScene` и используется сценой и `VistasWebUI`.

| Функция | Описание |
|---|---|
| `EstadoInterfaces()` | Создаёт внутреннее состояние без зарегистрированных интерфейсов. |
| `~EstadoInterfaces()` | Деструктор по умолчанию; освобождает состояние всех интерфейсов. |
| `EstadoInterfaces(const EstadoInterfaces &) = delete` | Копирующий конструктор удалён: `EstadoInterfaces` не копируется. |
| `EstadoInterfaces & operator =(const EstadoInterfaces &) = delete` | Удалённый оператор копирующего присваивания: `EstadoInterfaces` нельзя копировать. |
| `bool establecerEstado(InterfaceComponent * interfaz,const std::string & json)` | Заменяет дерево состояния интерфейса полученным JSON и помечает его для отправки. Возвращает `false`, если интерфейс равен null или текст не является корректным JSON. |
| `bool establecerValor(InterfaceComponent * interfaz,const std::string & ruta,const std::string & valorJson)` | Присваивает JSON-литерал по нормализованному пути в состоянии интерфейса, создавая промежуточные объекты, и помечает его для отправки. Возвращает `false`, если интерфейс равен null, литерал недопустим или путь не удаётся разрешить. |
| `const std::string * estadoPendiente(const InterfaceComponent * interfaz)` | Если состояние интерфейса изменилось с момента последней отправки, сериализует его и возвращает указатель на текст, действительный до следующего изменения; возвращает `nullptr`, если изменений нет или интерфейс не зарегистрирован. |
| `void marcarEnviado(const InterfaceComponent * interfaz)` | Помечает состояние интерфейса как уже отправленное на страницу. |
| `void definirSalida(InterfaceComponent * interfaz,const std::string & json)` | Заменяет выходное дерево интерфейса полученным JSON; игнорирует нулевые интерфейсы и недопустимый текст. |
| `const char * valor(InterfaceComponent * interfaz,const std::string & ruta)` | Возвращает значение по пути в выводе интерфейса, сериализованное в JSON, действительное до следующего чтения или изменения, или `nullptr`, если интерфейс или путь не существуют. |
| `void olvidar(const InterfaceComponent * interfaz)` | Отбрасывает состояние и вывод интерфейса. |
| `void vaciar()` | Отбрасывает состояние и вывод всех интерфейсов. |
| `static std::string normalizarRuta(const std::string & ruta)` | Возвращает путь с добавленной начальной косой чертой, если её нет; пустой путь остаётся пустым (корень). |

## [`WebUI/EstadoInterfaces.cpp`](../../FunshiEngineGL/src/WebUI/EstadoInterfaces.cpp)

### `struct EstadoInterfaces::Impl`

Внутреннее состояние `EstadoInterfaces`: отображение каждого `InterfaceComponent` на его запись состояния и вывода.

### `struct EstadoInterfaces::Impl::Entrada`

Данные интерфейса: JSON-дерево состояния и вывода, признак неотправленного состояния и строки, в которые сериализуются состояние и последнее прочитанное значение.

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `bool esIndice(const std::string & token)` | Возвращает `true`, если токен не пуст и содержит только цифры. |
| `std::vector<std::string> separarRuta(const std::string & ruta)` | Разбивает путь в стиле JSON Pointer на токены, разделённые `/`, игнорируя начальную косую черту и сохраняя промежуточные пустые токены; пустой путь даёт один пустой токен. |
| `bool fijarEnRuta(json & raiz,const std::string & ruta,json valor)` | Присваивает `valor` по пути внутри `raiz`, создавая недостающие промежуточные объекты (пустой путь заменяет корень). Возвращает `false`, если путь проходит через скаляр или индекс массива вне диапазона. |
| `const json * leerEnRuta(const json & raiz,const std::string & ruta)` | Возвращает указатель на узел JSON по пути (корень для `""` или `/`), проходя ключи объектов и индексы массивов, или `nullptr`, если путь не существует. |

## [`WebUI/IWebUIBackend.h`](../../FunshiEngineGL/src/WebUI/IWebUIBackend.h)

### `enum BotonRatonWebUI`

Кнопка мыши в терминах движка, которую каждый бэкенд преобразует в кнопку своего веб-движка: `Izquierdo`, `Derecho` или `Medio`.

### `class IWebUIBackend`

Интерфейс встроенного веб-движка, выполняющего интерфейсы на HTML, CSS и JavaScript: глобальные подпроцесс, запуск, прокачка сообщений и завершение, а для каждого представления — загрузка, размер, продвижение, обмен JSON-состоянием и выводом, рендеринг в текстуру, ввод и выгрузка. Состояние каждого представления передаётся в `VistaWebUI`; реализуется `BackendCefWebUI`, `BackendAndroidWebView` и `BackendNullWebUI`.

| Функция | Описание |
|---|---|
| `virtual ~IWebUIBackend() = default` | Виртуальный деструктор по умолчанию. |
| `virtual const char * nombre() const = 0` | Возвращает короткое стабильное имя бэкенда (например, `null` или `cef`). |
| `virtual int ejecutarSubproceso(int argc,char ** argv) = 0` | Выполняет роль подпроцесса веб-движка, если процесс был перезапущен в этом качестве. Возвращает код завершения (0 или больше), если это так, или -1, если движок должен продолжить запуск; вызывается в начале `main`. |
| `virtual bool inicializar(int argc,char ** argv) = 0` | Запускает глобальный веб-движок один раз на процесс при готовом графическом контексте. Возвращает `false`, если запустить не удалось. |
| `virtual void bombear() = 0` | Прокачивает цикл сообщений веб-движка; вызывается раз в кадр в главном потоке. |
| `virtual bool cargar(VistaWebUI & vista,const std::string & rutaHtml,int ancho,int alto,std::string & error) = 0` | Создаёт представление, загружает HTML и резервирует область отрисовки; при успехе оставляет представление загруженным. Возвращает `false` с причиной в `error`, если это не удалось. |
| `virtual void redimensionar(VistaWebUI & vista,int ancho,int alto) = 0` | Меняет область представления. |
| `virtual void actualizar(VistaWebUI & vista,float deltaTime) = 0` | Продвигает представление на один кадр; `deltaTime` в секундах. |
| `virtual void establecerEstado(VistaWebUI & vista,const std::string & jsonEstado) = 0` | Передаёт странице JSON-состояние, подготовленное движком (`FunshiUI.actualizar(estado)`). |
| `virtual std::string leerSalida(VistaWebUI & vista) = 0` | Возвращает текущий вывод страницы (`FunshiUI.salida`) как текст JSON или пустую строку, если его нет. |
| `virtual std::uint64_t render(VistaWebUI & vista) = 0` | Загружает текущий кадр в текстуру представления, обновляет `textura` и `handleImGui` и возвращает handle (0, если кадра ещё нет). |
| `virtual void ratonMover(VistaWebUI & vista,int x,int y) = 0` | Отправляет представлению перемещение мыши в локальных координатах. |
| `virtual void ratonBoton(VistaWebUI & vista,BotonRatonWebUI boton,bool abajo) = 0` | Отправляет представлению нажатие (`abajo`) или отпускание кнопки мыши. |
| `virtual void ratonRueda(VistaWebUI & vista,float delta) = 0` | Отправляет представлению прокрутку колеса мыши. |
| `virtual void tecla(VistaWebUI & vista,int codigo,bool abajo,bool repetir) = 0` | Отправляет представлению клавишу по коду GLFW, нажатую или отпущенную, с признаком автоповтора. |
| `virtual void foco(VistaWebUI & vista,bool activo) = 0` | Уведомляет представление о получении или потере фокуса. |
| `virtual void descargar(VistaWebUI & vista) = 0` | Освобождает представление и его состояние в бэкенде, делая `VistaWebUI` недействительным. |
| `virtual void apagar() = 0` | Завершает глобальный веб-движок; должен вызываться после выгрузки всех представлений. |

## [`WebUI/VistaWebUI.h`](../../FunshiEngineGL/src/WebUI/VistaWebUI.h)

### `struct VistaWebUI`

Веб-интерфейс, смонтированный бэкендом, который движок сохраняет и возвращает бэкенду при каждом вызове: путь к HTML, имя бэкенда, непрозрачный дескриптор, handle текстуры и дескриптор для ImGui, размер области, признак загрузки, последняя ошибка и отметка изменения HTML для горячей перезагрузки.

| Функция | Описание |
|---|---|
| `bool valida() const` | Возвращает `true`, если представление закончило загрузку. |

## [`WebUI/VistasWebUI.h`](../../FunshiEngineGL/src/WebUI/VistasWebUI.h)

### `class VistasWebUI`

Набор живых веб-представлений сцены, по одному на каждый активный `InterfaceComponent`. Управляет их жизненным циклом через `WebUIRuntime`: загрузка, перезагрузка при изменении пути или файла на диске, изменение размера, покадровое продвижение и рендеринг, обмен состоянием с `EstadoInterfaces` и выгрузка исчезающих интерфейсов.

| Функция | Описание |
|---|---|
| `void sincronizar(const std::vector<InterfaceComponent * > & interfaces,int anchoContenedor,int altoContenedor,float deltaTime,EstadoInterfaces * estado=nullptr)` | Для каждого активного интерфейса загружает его представление, перезагружает его, если изменился путь или дата HTML, или изменяет его размер; затем продвигает его, передаёт ему неотправленное состояние, сохраняет его вывод в `estado` (если он не нулевой) и рендерит его. В конце выгружает представления интерфейсов, отсутствующих в списке, и забывает их состояние. |
| `const VistaWebUI * buscar(const InterfaceComponent * interfaz) const` | Возвращает живое представление интерфейса или `nullptr`, если его нет. |
| `VistaWebUI * buscar(const InterfaceComponent * interfaz)` | Возвращает живое представление интерфейса с доступом на запись или `nullptr`, если его нет; представления не создаёт. |
| `void vaciar()` | Выгружает все представления и очищает множество. |

## [`WebUI/VistasWebUI.cpp`](../../FunshiEngineGL/src/WebUI/VistasWebUI.cpp)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `void medidasDe(const InterfaceComponent * interfaz,int anchoContenedor,int altoContenedor,int & ancho,int & alto)` | Вычисляет область представления интерфейса: весь контейнер, если используется автоматический размер, или фиксированный размер компонента. |
| `SelloEscrituraWebUI selloDe(const std::string & rutaHtml)` | Возвращает дату последнего изменения HTML в наносекундах или `std::nullopt`, если путь пуст или файл не удаётся прочитать. |
| `void sellar(VistaWebUI & vista)` | Сохраняет в представлении текущую метку изменения его HTML. |

## [`WebUI/WebUIRuntime.h`](../../FunshiEngineGL/src/WebUI/WebUIRuntime.h)

### `class WebUIRuntime`

Единая статическая точка доступа к подсистеме веб-интерфейсов: ведёт реестр бэкендов, выбирает активный и направляет ему все операции представлений. Если реального бэкенда нет или выбранный не запускается, использует `BackendNullWebUI`.

| Функция | Описание |
|---|---|
| `static bool soporteBackendReal()` | Возвращает `true`, если зарегистрирован какой-либо backend, отличный от нулевого. |
| `static const char * nombreBackendActivo()` | Возвращает имя активного бэкенда. |
| `static bool seleccionarBackend(const std::string & nombre)` | Делает активным backend с этим именем. Возвращает `false` и сохраняет текущий, если такой не зарегистрирован. |
| `static IWebUIBackend & backendActivo()` | Возвращает активный бэкенд или нулевой, если выбранный не зарегистрирован. |
| `static int ejecutarSubproceso(int argc,char ** argv)` | Опрашивает каждый зарегистрированный бэкенд, является ли этот процесс его подпроцессом, и возвращает код завершения первого, который его выполнит, или -1, если ни один. |
| `static bool inicializar(int argc,char ** argv)` | Инициализирует активный бэкенд; если он не запускается и не является нулевым, выбирает нулевой и инициализирует его. Возвращает, остался ли инициализированный бэкенд. |
| `static void bombear()` | Прокачивает цикл сообщений активного бэкенда. |
| `static VistaWebUI cargar(const std::string & rutaHtml,int ancho,int alto,std::string & error)` | Создаёт `VistaWebUI`, просит активный бэкенд загрузить HTML с заданным размером и возвращает его; при ошибке представление остаётся незагруженным, а причина — в `error`. |
| `static void redimensionar(VistaWebUI & vista,int ancho,int alto)` | Передаёт изменение размера представления активному бэкенду. |
| `static void actualizar(VistaWebUI & vista,float deltaTime)` | Передаёт продвижение представления активному бэкенду. |
| `static void establecerEstado(VistaWebUI & vista,const std::string & jsonEstado)` | Пересылает активному бэкенду JSON-состояние для представления. |
| `static std::string leerSalida(VistaWebUI & vista)` | Возвращает JSON-вывод представления, прочитанный активным бэкендом. |
| `static std::uint64_t render(VistaWebUI & vista)` | Перенаправляет рендеринг представления активному backend и возвращает handle его текстуры. |
| `static void ratonMover(VistaWebUI & vista,int x,int y)` | Передаёт перемещение мыши активному бэкенду. |
| `static void ratonBoton(VistaWebUI & vista,int boton,bool abajo)` | Преобразует индекс кнопки (1 — правая, 2 — средняя, любой другой — левая) в `BotonRatonWebUI` и передаёт его активному бэкенду. |
| `static void ratonRueda(VistaWebUI & vista,float delta)` | Передаёт прокрутку колеса активному бэкенду. |
| `static void tecla(VistaWebUI & vista,int codigo,bool abajo,bool repetir)` | Перенаправляет клавишу активному backend. |
| `static void foco(VistaWebUI & vista,bool activo)` | Пересылает изменение фокуса активному бэкенду. |
| `static void descargar(VistaWebUI & vista)` | Передаёт выгрузку представления активному бэкенду. |
| `static void apagar()` | Завершает все зарегистрированные бэкенды. |

## [`WebUI/WebUIRuntime.cpp`](../../FunshiEngineGL/src/WebUI/WebUIRuntime.cpp)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `std::map<std::string,std::unique_ptr<IWebUIBackend>> & registro()` | Возвращает статический реестр backend-ов по имени; при первом обращении вставляет backend `null` и, если сборка выполнена с CEF, backend `cef`. |
| `std::string & backendSeleccionado()` | Возвращает ссылку на имя активного бэкенда, однократно инициализированное первым зарегистрированным бэкендом, отличным от `null`, или `null`, если другого нет. |
