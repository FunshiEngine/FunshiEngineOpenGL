# Справочник API — Configuracion

[Español](Configuracion.md) · [English](Configuracion.en.md) · [Português](Configuracion.pt.md) · **Русский** · [Deutsch](Configuracion.de.md) · [日本語](Configuracion.ja.md)

Постоянная конфигурация редактора и управление проектами на диске. Разрешает корень данных `FunshiEngine-DATA` и пути каждого проекта, читает и записывает в JSON общую конфигурацию и конфигурацию проекта (внешний вид, сочетания клавиш, производительность, темы, внешние приложения по расширению) и поддерживает реестр проектов, файлы `.fnep`, импорт проектов и публикацию расположения движка для других инструментов.

Каждый файл `FunshiEngineGL/src/` приводится со своими классами, структурами, объединениями и перечислениями; под каждым типом — таблица со всеми его функциями-членами. Функции, не принадлежащие типу (свободные, уровня пространства имён или внутренние для файла), перечислены в конце каждого файла.

## [`Configuracion/Apariencia.h`](../../FunshiEngineGL/src/Configuracion/Apariencia.h)

### `enum RolTema`

Перечисление цветовых ролей интерфейса, которые пользователь может настраивать: `FondoVentana`, `FondoPanel`, `FondoPopup`, `Texto`, `TextoAtenuado`, `Borde`, `BarraMenu`, `BarraTitulo` и `Campo`. `Count` обозначает количество ролей и определяет размер `Apariencia::roles`.

### `enum RolEstado`

Перечисление цветов состояния интерфейса: `Error`, `Aviso`, `Exito` и `Atenuado`; `Count` задаёт их количество и индексирует `Apariencia::estados`.

### `enum SkyboxPreset`

Перечисление процедурных пресетов skybox окна просмотра: `Personalizado` (использует цвета фона, заданные пользователем), `DiaDespejado`, `Atardecer`, `NocheEstrellada`, `Nublado` и `Estudio`. Их целочисленные значения сохраняются в конфигурации.

### `struct ColorOpcional`

Цвет RGBA, который может быть настроен или не настроен. Когда `personalizado` ложно, значение `rgba` игнорируется, и потребитель использует цвет темы; используется ролями, состояниями, подсветкой и маркерами `Apariencia`.

| Функция | Описание |
|---|---|
| `void fijar(float r,float g,float b,float a=1.0f)` | Помечает цвет как пользовательский и присваивает компоненты `r`, `g`, `b` и `a` (альфа по умолчанию 1). |
| `void restablecer()` | Сбрасывает цвет в начальное состояние: не пользовательский и RGBA (0, 0, 0, 1). |

### `struct Apariencia`

Профиль внешнего вида редактора: светлая или тёмная тема, чёрно-белый режим, акцентный цвет, цвета неба окна просмотра или пресет skybox, радиус размытия пола, цвет каркаса коллайдеров и настраиваемые цвета по ролям, состояниям, подсветке и маркерам источников света и камер. Сохраняется в общей конфигурации и используется темой ImGui и рендерингом окна просмотра через `AparienciaUtil`.

| Функция | Описание |
|---|---|
| `ColorOpcional & rol(RolTema r)` | Возвращает изменяемую ссылку на настраиваемый цвет роли `r`. |
| `const ColorOpcional & rol(RolTema r) const` | Возвращает константную ссылку на настраиваемый цвет роли `r`. |
| `ColorOpcional & estado(RolEstado e)` | Возвращает изменяемую ссылку на цвет состояния `e`. |
| `const ColorOpcional & estado(RolEstado e) const` | Возвращает константную ссылку на цвет состояния `e`. |
| `void restablecer()` | Сбрасывает весь профиль к значениям по умолчанию `Apariencia`. |

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `inline bool operator ==(const ColorOpcional & a,const ColorOpcional & b)` | Сравнивает два `ColorOpcional`: они равны, если оба не пользовательские или если оба пользовательские и имеют четыре одинаковые компоненты. |
| `inline bool operator !=(const ColorOpcional & a,const ColorOpcional & b)` | Возвращает отрицание `operator==` для двух `ColorOpcional`. |
| `inline bool operator ==(const Apariencia & a,const Apariencia & b)` | Сравнивает два профиля оформления поле за полем: акцент, фоны, цвет коллайдера, роли, состояния, флаги темы, пресет skybox, радиус размытия, подсветку и маркеры. |
| `inline bool operator !=(const Apariencia & a,const Apariencia & b)` | Возвращает отрицание `operator==` для двух `Apariencia`. |
| `inline float luminancia(float r,float g,float b)` | Возвращает линейную яркость цвета RGB с коэффициентами 0.2126, 0.7152 и 0.0722. |
| `inline void aGris(const float in[3],float out[3])` | Преобразует цвет `in` в оттенки серого, записывая его яркость во все три компонента `out`. |
| `inline bool esSkyboxPresetValido(int valor)` | Возвращает `true`, если `valor` находится в диапазоне допустимых пресетов skybox. |
| `inline SkyboxPreset skyboxPresetDesdeEntero(int valor)` | Преобразует целое число в `SkyboxPreset`; возвращает `Personalizado`, если значение вне диапазона. |
| `inline const char * claveSkyboxPreset(SkyboxPreset p)` | Возвращает текстовый ключ пресета skybox (`"personalizado"`, `"dia_despejado"`, `"atardecer"`, `"noche_estrellada"`, `"nublado"` или `"estudio"`), используемый при сериализации. |
| `inline SkyboxPreset skyboxPresetDesdeClave(const char * clave)` | Преобразует текстовый ключ в `SkyboxPreset`; возвращает `Personalizado`, если ключ нулевой или не распознан. |
| `inline SkyboxPreset skyboxPresetEfectivo(const Apariencia & ap)` | Возвращает фактически применяемый пресет skybox: `Personalizado`, если активен чёрно-белый режим, иначе проверенный сохранённый пресет. |
| `inline void fondoEfectivoSuperior(const Apariencia & ap,float out[3])` | Записывает в `out` цвет верхней части неба: белый или чёрный в зависимости от темы в чёрно-белом режиме, фиксированный цвет активного пресета или `fondoSuperior`, если пресет — `Personalizado`. |
| `inline void fondoEfectivoInferior(const Apariencia & ap,float out[3])` | Записывает в `out` цвет нижней части неба: белый или чёрный в зависимости от темы в чёрно-белом режиме, фиксированный цвет активного пресета или `fondoInferior`, если пресет — `Personalizado`. |
| `inline void fondoEfectivo(const Apariencia & ap,float out[3])` | Записывает в `out` среднее эффективных верхнего и нижнего цветов неба, используемое как единый цвет фона. |
| `inline void colorColliderEfectivo(const Apariencia & ap,bool colorPersonalizado,const float colorPropio[4],float out[4])` | Записывает в `out` цвет каркаса коллайдера: использует `colorPropio`, если `colorPersonalizado` истинно и не равно null, или глобальный цвет профиля; в чёрно-белом режиме принудительно задаёт RGB чёрным (светлая тема) или белым (тёмная тема), сохраняя альфу. |
| `inline void colorColliderEfectivo(const Apariencia & ap,float out[4])` | Записывает в `out` глобальный цвет каркаса коллайдеров без собственного цвета компонента. |
| `inline void grillaEfectiva(const Apariencia & ap,const float componente[3],float out[3])` | Записывает в `out` цвет сетки: полученный `componente` или, в чёрно-белом режиме, чёрный при светлой теме и белый при тёмной. |
| `inline void ejeContraste(const float base[3],const float grilla[3],float out[3])` | Корректирует цвет оси так, чтобы его яркость отличалась от яркости сетки не менее чем на `kContrasteEjeMin`, масштабируя `base` в сторону затемнения или осветления (максимальный коэффициент 3, компоненты обрезаются до 1). Если контраст уже достаточен или основа чёрная, копирует `base` без изменений. |
| `inline const char * claveRolTema(RolTema r)` | Возвращает ключ JSON роли темы (например, `"fondoVentana"` или `"texto"`); возвращает пустую строку для `Count`. |
| `inline const char * claveRolEstado(RolEstado e)` | Возвращает ключ JSON роли состояния (`"error"`, `"aviso"`, `"exito"` или `"atenuado"`); возвращает пустую строку для `Count`. |
| `inline float luminanciaRelativa(const float c[3])` | Вычисляет относительную яркость sRGB цвета по WCAG: ограничивает каждую компоненту диапазоном [0, 1], линеаризует её и применяет коэффициенты 0.2126, 0.7152 и 0.0722. |
| `inline float contraste(const float a[3],const float b[3])` | Возвращает коэффициент контрастности WCAG между двумя цветами, `(L1 + 0.05) / (L2 + 0.05)`, где L1 — бо́льшая относительная яркость; результат находится в пределах от 1 до 21. |
| `inline void resaltadoEfectivo(const Apariencia & ap,float out[3])` | Записывает в `out` цвет подсветки выделения: пользовательский цвет из `resaltado` или, если он не задан, акцентный; в чёрно-белом режиме использует чёрный при светлой теме и белый при тёмной. |
| `inline void marcadorEfectivo(const Apariencia & ap,const ColorOpcional & c,const float porDefecto[3],float out[3])` | Записывает в `out` цвет маркера вьюпорта (источника света или камеры): цвет из `c`, если он пользовательский, или `porDefecto` в противном случае; в чёрно-белом режиме переводит его в серый по яркости. |

## [`Configuracion/AppsPorExtension.h`](../../FunshiEngineGL/src/Configuracion/AppsPorExtension.h)

### `struct AppsPorExtension::detalle::Cache`

Кэш в памяти отображения расширение → приложение, прочитанного с диска. Хранит путь, признак существования файла, дату его изменения, отображение и признак действительности записи.

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `inline std::string rutaPorDefecto()` | Возвращает путь к файлу `AppsPorExtension.json`, расположенному в той же папке, что и общая конфигурация. |
| `inline std::string normalizarExtension(std::string ext)` | Нормализует расширение: удаляет пробелы по краям, добавляет точку в начало, если её нет, и приводит к нижнему регистру. Возвращает пустую строку, если вход состоял только из пробелов. |
| `inline std::string recortar(std::string s)` | Возвращает строку без пробельных символов в начале и в конце. |
| `inline std::string nombreLegible(const std::string & comandoApp)` | Возвращает имя файла команды внешнего приложения (последний компонент пути) для отображения в интерфейсе; если файлового компонента нет, возвращает обрезанную команду, а при пустой команде — пустую строку. |
| `inline std::mutex & mutexCache()` | Возвращает статический mutex, защищающий доступ к кэшу карты приложений. |
| `inline Cache & cache()` | Возвращает единственный статический экземпляр кэша карты приложений. |
| `inline std::string resolverRuta(const std::string & ruta)` | Возвращает `ruta` или путь по умолчанию к `AppsPorExtension.json`, если он пуст. |
| `inline std::map<std::string,std::string> cargarSinCache(const std::string & ruta)` | Читает JSON из `ruta` без использования кэша и возвращает отображение нормализованных расширений на команды; принимает записи под ключом `"apps"` или в корне и игнорирует значения, которые не являются текстом или оказываются пустыми. |
| `inline std::map<std::string,std::string> leerTodos(const std::string & rutaArchivo={})` | Возвращает полную карту «расширение → команда приложения». Повторно использует кэш, если путь, существование файла и дата его изменения не изменились; иначе перезагружает с диска. Захватывает mutex кэша. |
| `inline std::string obtener(const std::string & extension,const std::string & rutaArchivo={})` | Возвращает команду внешнего приложения, назначенную `extension` (нормализованному), или пустую строку, если её нет; в этом случае файл открывается текстовым редактором движка. |
| `inline void guardarMapa(const std::map<std::string,std::string> & mapa,const std::string & rutaArchivo={})` | Записывает нормализованную карту на диск в формате `{"version": 1, "apps": {...}}` через `ConfigPersistence::escribirJson` и обновляет кэш картой и новой датой изменения под mutex. |
| `inline void establecer(const std::string & extension,const std::string & comandoApp,const std::string & rutaArchivo={})` | Назначает `comandoApp` указанному расширению и сохраняет отображение на диск; если команда пустая, удаляет запись. Ничего не делает, если расширение пустое. |
| `inline void quitar(const std::string & extension,const std::string & rutaArchivo={})` | Удаляет приложение, назначенное расширению, и сохраняет карту; эквивалентно `establecer` с пустой командой. |
| `inline void invalidarCache()` | Очищает кэш карты приложений под mutex, чтобы следующее чтение снова прочитало файл. |

## [`Configuracion/AtajosTecladoEditor.h`](../../FunshiEngineGL/src/Configuracion/AtajosTecladoEditor.h)

### `enum AccionEditor`

Перечисление действий редактора, которые можно назначить сочетанию клавиш: перемещение камеры, захват курсора, сохранение, отмена и повтор, выделение, показ и скрытие интерфейса, управление симуляцией, режимы гизмо и направляющие осей. `Total` задаёт количество действий и индексирует массивы сочетаний и метаданных.

### `enum CategoriaAtajoEditor`

Перечисление категорий, по которым группируются сочетания клавиш редактора в интерфейсе настроек: `Navegacion`, `Edicion`, `Interfaz`, `Simulacion` и `Gizmo`.

### `struct CombinacionTecla`

Сочетание клавиш, назначенное действию: каноническое имя клавиши в формате GLFW без префикса (например, `"W"`, `"SPACE"`, `"F5"`, `"D1"`) и модификаторы Ctrl, Shift и Alt. Сочетание без клавиши и без модификаторов считается пустым.

| Функция | Описание |
|---|---|
| `bool tieneModificadores() const` | Возвращает `true`, если комбинация включает хотя бы один из модификаторов Ctrl, Shift или Alt. |
| `bool vacia() const` | Возвращает `true`, если в комбинации нет ни клавиши, ни модификаторов, то есть действие не назначено. |
| `bool operator ==(const CombinacionTecla & o) const` | Возвращает `true`, если у обоих сочетаний одинаковые клавиша и модификаторы. |
| `bool operator !=(const CombinacionTecla & o) const` | Возвращает отрицание `operator==` для двух сочетаний клавиш. |
| `std::string formatear() const` | Возвращает читаемый текст сочетания, например `"Ctrl+Shift+S"`; цифровые клавиши `D0`–`D9` отображаются своей цифрой, сочетание только из модификаторов опускает завершающий `+`, а пустое возвращает `"Sin asignar"`. |

### `struct MetadatoAccionEditor`

Статические метаданные действия редактора: ключ JSON, подпись для интерфейса, категория, сочетание по умолчанию, признак непрерывного движения (без модификаторов, обрабатывается, пока клавиша нажата) и признак срабатывания только по модификаторам.

### `class MapaAtajosEditor`

Карта сочетаний клавиш редактора: хранит `CombinacionTecla` для каждого `AccionEditor` и предоставляет таблицу имён и кодов клавиш GLFW, метаданные каждого действия, значения по умолчанию для 3D- и 2D-проектов, проверки соответствия событиям клавиатуры и обнаружение конфликтов.

| Функция | Описание |
|---|---|
| `MapaAtajosEditor()` | Конструктор: инициализирует все действия их сочетаниями по умолчанию для 3D-режима. |
| `static inline const std::array<std::pair<const char *,int>,85> & tablaTeclas()` | Возвращает статическую таблицу из 85 пар «каноническое имя → код клавиши GLFW» (буквы, цифры `D0`–`D9`, знаки, клавиши навигации, F1–F12, цифровая клавиатура и `LEFT_SHIFT`). |
| `static inline std::string normalizarNombre(const std::string & raw)` | Приводит имя клавиши к верхнему регистру и преобразует одиночную цифру в каноническую форму с префиксом `D` (например, `"1"` → `"D1"`). |
| `static inline int codigoDeNombre(const std::string & nombre)` | Возвращает код GLFW, соответствующий нормализованному имени клавиши, включая Shift, Control и Alt с обеих сторон; возвращает -1, если имя пусто или не распознано. |
| `static inline std::string nombreDeCodigo(int codigo)` | Возвращает каноническое имя кода клавиши GLFW, включая правые модификаторы и модификаторы Control или Alt; возвращает пустую строку, если кода нет в таблице. |
| `static inline bool esModificadorPuro(int codigo)` | Возвращает `true`, если код GLFW соответствует клавише-модификатору (Shift, Control, Alt или Super, левой или правой; коды с 340 по 347). |
| `static inline const char * nombreCategoria(CategoriaAtajoEditor cat)` | Возвращает отображаемое имя категории горячих клавиш; `Gizmo` отображается как `"Gizmo y guias"`, а неизвестное значение — как `"General"`. |
| `static inline const std::array<MetadatoAccionEditor,kTotalAccionesEditor> & metadatos()` | Возвращает статическую таблицу метаданных всех действий редактора с их ключом JSON, меткой, категорией и сочетанием по умолчанию (например, WASD для камеры, Ctrl+S для сохранения и F5–F7 для симуляции). |
| `static inline const MetadatoAccionEditor & metadato(AccionEditor accion)` | Возвращает метаданные указанного действия. |
| `static inline bool accionPorClaveJson(const std::string & clave,AccionEditor & out)` | Ищет действие, JSON-ключ которого совпадает с `clave`, и записывает его в `out`. Возвращает `false`, если такого нет. |
| `static inline MapaAtajosEditor porDefecto3D()` | Возвращает карту с сочетаниями по умолчанию для 3D-проектов. |
| `static inline MapaAtajosEditor porDefecto2D()` | Возвращает карту с сочетаниями по умолчанию для 2D-проектов, в которой «вперёд» и «назад» используют Space и левый Shift, а «вверх» и «вниз» — W и S. |
| `void restablecer(bool modo2D=false)` | Сбрасывает все действия к их комбинации по умолчанию, в 2D-варианте, если `modo2D` истинно. |
| `void restablecerAccion(AccionEditor accion,bool modo2D=false)` | Сбрасывает действие к его комбинации по умолчанию; в 2D-режиме меняет местами клавиши вперёд/назад и вверх/вниз камеры. |
| `const CombinacionTecla & obtener(AccionEditor accion) const` | Возвращает сочетание клавиш, назначенное действию. |
| `void establecer(AccionEditor accion,CombinacionTecla combinacion)` | Назначает сочетание действию, применяя его ограничения: в действиях только с модификаторами отбрасывает клавишу, нормализует имя клавиши, игнорирует назначение, если клавиша не распознана, очищает модификаторы, если клавиша пуста, а в непрерывных движениях всегда их отбрасывает. |
| `bool coincide(AccionEditor accion,int codigoGlfw,int modsGlfw) const` | Возвращает `true`, если код клавиши и маска модификаторов события GLFW точно совпадают с сочетанием действия; возвращает `false`, если у действия нет клавиши. |
| `bool coincideModificadores(AccionEditor accion,bool ctrl,bool shift,bool alt) const` | Возвращает `true`, если действию назначены только модификаторы и полученное состояние Ctrl, Shift и Alt точно с ними совпадает. |
| `bool coincideModificadoresGlfw(AccionEditor accion,int modsGlfw) const` | То же, что `coincideModificadores`, но принимает маску модификаторов GLFW (`0x1` Shift, `0x2` Ctrl, `0x4` Alt). |
| `bool coincideTecla(AccionEditor accion,int codigoGlfw) const` | Возвращает `true`, если код клавиши GLFW совпадает с клавишей действия, без сравнения модификаторов; используется для действий непрерывного движения. |
| `std::vector<AccionEditor> conflictosPara(AccionEditor accion) const` | Возвращает другие действия, имеющие точно такое же сочетание, как `accion`; список остаётся пустым, если действие не назначено. |
| `bool operator ==(const MapaAtajosEditor & o) const` | Возвращает `true`, если в обеих картах одинаковые сочетания для всех действий. |
| `bool operator !=(const MapaAtajosEditor & o) const` | Возвращает отрицание `operator==` для двух карт горячих клавиш. |

### `struct GestorPerfilesAtajosEditor`

Менеджер профилей сочетаний клавиш редактора: содержит глобальные профили 3D и 2D, пользовательские профили по имени и назначение профиля каждому проекту. Определяет активную карту в зависимости от проекта и его размерности и сохраняется внутри конфигурации редактора.

| Функция | Описание |
|---|---|
| `static inline bool esReservado(const std::string & id)` | Возвращает `true`, если идентификатор зарезервирован: пустой, `"__global_3d__"`, `"__global_2d__"` или `"__auto__"`. |
| `void restablecer()` | Сбрасывает глобальные профили к значениям по умолчанию и удаляет пользовательские профили и назначения по проектам. |
| `const MapaAtajosEditor & resolverParaProyecto(const std::string & nombreProyecto,bool esProyecto2D) const` | Возвращает карту сочетаний клавиш, соответствующую проекту: назначенный профиль, если он существует; при отсутствии допустимого назначения — глобальный 2D или 3D в зависимости от `esProyecto2D`. |
| `std::string perfilAsignadoA(const std::string & nombreProyecto) const` | Возвращает идентификатор профиля, назначенного проекту, или пустую строку, если назначения нет, выбран автоматический режим или назначенный пользовательский профиль не существует. |
| `void asignarPerfilAProyecto(const std::string & nombreProyecto,const std::string & perfilId)` | Назначает профиль проекту, если профиль глобальный или существующий пользовательский; при пустом идентификаторе или `"__auto__"` удаляет назначение, чтобы использовался автоматический профиль. |
| `bool crearPerfil(const std::string & nombre,const MapaAtajosEditor & base)` | Создаёт пользовательский профиль с указанными именем и базовым отображением. Возвращает `false`, если имя зарезервировано или уже существует. |
| `std::string crearOAsignarPerfilParaProyecto(const std::string & nombreProyecto,bool esProyecto2D)` | Гарантирует, что у проекта есть собственный профиль с именем `"Proyecto: <nombre>"`, создавая его как копию текущего разрешённого отображения, если он не существует, и назначает его проекту. Возвращает имя профиля или пустую строку, если имя проекта пустое. |
| `bool eliminarPerfil(const std::string & nombre)` | Удаляет пользовательский профиль и снимает назначения проектов, которые его использовали. Возвращает `false`, если имя зарезервировано или не существует. |
| `MapaAtajosEditor * obtenerMutable(const std::string & perfilId)` | Возвращает изменяемый указатель на указанный профиль (глобальный или пользовательский) или `nullptr`, если его нет. |
| `const MapaAtajosEditor & obtener(const std::string & perfilId,bool fallback2D=false) const` | Возвращает указанный профиль; если его нет, возвращает глобальный 2D или 3D в зависимости от `fallback2D`. |
| `void renombrarProyecto(const std::string & anterior,const std::string & nuevo)` | Переносит назначение профиля переименованного проекта на его новое имя; если проект использовал свой автоматический профиль `"Proyecto: <anterior>"` и новое имя свободно, также переименовывает этот профиль. |
| `void eliminarProyecto(const std::string & nombre)` | Удаляет назначение профиля указанного проекта. |
| `bool operator ==(const GestorPerfilesAtajosEditor & o) const` | Возвращает `true`, если у обоих менеджеров одинаковые глобальные профили, пользовательские профили и назначения. |
| `bool operator !=(const GestorPerfilesAtajosEditor & o) const` | Возвращает отрицание `operator==` для двух менеджеров профилей. |

## [`Configuracion/CamaraEdicion.h`](../../FunshiEngineGL/src/Configuracion/CamaraEdicion.h)

### `struct CamaraEdicion`

Сохраняемое состояние свободной камеры окна просмотра редактора для сцены: признак настройки, позиция, поворот в виде кватерниона, поле зрения, ортографический размер и тип проекции (0 — перспективная, 1 — ортографическая). Сохраняется в конфигурации проекта.

| Функция | Описание |
|---|---|
| `bool operator ==(const CamaraEdicion & o) const` | Возвращает `true`, если у обеих камер одинаковы признак настройки, позиция, поворот, поле зрения, ортографический размер и проекция. |
| `bool operator !=(const CamaraEdicion & o) const` | Возвращает отрицание `operator==` для двух `CamaraEdicion`. |

### `struct EstadoEscenaEditor`

Состояние редактора, связанное со сценой: идентификатор активной камеры (-1, если её нет) и свободная камера редактирования. `ConfigPersistence::Proyecto` хранит по одному на сцену.

| Функция | Описание |
|---|---|
| `bool operator ==(const EstadoEscenaEditor & o) const` | Возвращает `true`, если у обоих состояний одна и та же активная камера и одна и та же камера редактирования. |
| `bool operator !=(const EstadoEscenaEditor & o) const` | Возвращает отрицание `operator==` для двух `EstadoEscenaEditor`. |

## [`Configuracion/ConfigPersistence.h`](../../FunshiEngineGL/src/Configuracion/ConfigPersistence.h)

### `class ConfigPersistence`

Сериализация конфигурации редактора в JSON. Определяет структуры `General` (глобальная конфигурация) и `Proyecto` (конфигурация проекта) и предоставляет статические функции для их чтения и записи на диск, а также для преобразования `Apariencia` в JSON и обратно.

| Функция | Описание |
|---|---|
| `static void escribirJson(const std::string & ruta,const nlohmann::json & j)` | Атомарно записывает JSON в `ruta`, создавая родительские каталоги; делегирует внутренней функции `escribirJson`. |
| `static nlohmann::json leerJson(const std::string & ruta)` | Считывает JSON из `ruta`; возвращает пустой объект, если файл отсутствует или недопустим. |
| `static General cargarGeneral(const std::string & ruta="")` | Загружает общую конфигурацию из `ruta` или из канонического пути, если он пуст, допуская отсутствующий или недопустимый файл со значениями по умолчанию. Читает нормализованный язык, чувствительность, громкость, масштаб, внешний вид, карты сочетаний клавиш 3D и 2D, пользовательские профили, назначения по проектам и моды; если `ultimoProyecto` нет, также читает раздел `menu`. |
| `static void guardarGeneral(const General & g,const std::string & ruta="")` | Сериализует общую конфигурацию в JSON (язык, чувствительности, громкость, масштаб, оформление, карты горячих клавиш 3D и 2D, пользовательские профили, назначения по проектам и моды) и атомарно записывает её в `ruta` или по каноническому пути. В качестве карты 3D использует `atajosEditor`, когда глобальная карта 3D имеет значения по умолчанию, а `atajosEditor` — нет. |
| `static Proyecto cargarProyecto(const std::string & nombreProyecto,const std::string & ruta="")` | Загружает конфигурацию проекта из `ruta` или из её канонического пути; если путь пуст и явный путь не задан, пробует `Memory/Configuracion.json`. Читает раздел `editor` (гизмо, камеры, сцены, размерность, окна) и моды, подставляя значения по умолчанию для отсутствующих данных. |
| `static void guardarProyecto(const Proyecto & p,const std::string & nombreProyecto,const std::string & ruta="")` | Сохраняет конфигурацию проекта поверх существующего JSON на диске, сохраняя неизвестные ключи; эквивалентно `guardarProyectoFusionado` без базового состояния. |
| `static Proyecto guardarProyectoFusionado(const Proyecto & actual,const Proyecto * base,const std::string & nombreProyecto,const std::string & ruta="")` | Записывает конфигурацию проекта, сохраняя неизвестные ключи файла. Если файл существует на диске и передан `base`, каждое поле получает локальное значение, когда оно отличается от `base`, и значение с диска в противном случае, а карты сцен, окон и модов сливаются по ключу. Возвращает итоговую записанную конфигурацию. |
| `static nlohmann::json aparienciaToJson(const Apariencia & a)` | Преобразует `Apariencia` в JSON с темой, чёрно-белым режимом, акцентом, верхним и нижним цветами неба, ключом пресета skybox, радиусом размытия, цветом коллайдеров и, при наличии, объектом `colores` с пользовательскими цветами. |
| `static Apariencia jsonToApariencia(const nlohmann::json & j)` | Строит `Apariencia` из JSON, проверяя каждое поле: если отсутствуют `fondoSuperior` или `fondoInferior`, использует ключ `fondo`, ограничивает цвета неба и коллайдера диапазоном [0, 1], принимает пресет как ключ или целое число, ограничивает `radioDifuminado` допустимым диапазоном и считывает пользовательские цвета. |
| `static nlohmann::json coloresToJson(const Apariencia & a)` | Возвращает объект JSON только с пользовательскими цветами оформления (роли, состояния, подсветка и маркеры), индексированными по их ключу. |
| `static void jsonAColores(const nlohmann::json & j,Apariencia & a)` | Считывает из объекта JSON `colores` пользовательские цвета ролей, состояний, подсветки и маркеров и задаёт их в `a`; игнорирует недопустимые записи. |

### `struct ConfigPersistence::General`

Глобальная конфигурация редактора, сохраняемая в `Configuraciones/Configuracion.json`: последний открытый проект, язык, чувствительность камеры, общая громкость, масштаб интерфейса, профиль внешнего вида, сочетания клавиш и их профили, а также включённые моды движка.

### `struct ConfigPersistence::Proyecto`

Конфигурация проекта, сохраняемая в `Memory/ConfiguracionProyecto.json`: окно камер, операция и пространство гизмо, активная камера и камера редактирования открытой сцены, состояние по сценам, размерность 2D/3D, открытые панели и включённые моды проекта.

## [`Configuracion/ConfigPersistence.cpp`](../../FunshiEngineGL/src/Configuracion/ConfigPersistence.cpp)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `int pidActualConfig()` | Возвращает идентификатор текущего процесса (`_getpid` в Windows, `getpid` в остальных системах), используемый для именования временных файлов. |
| `void escribirJson(const std::string & ruta,const nlohmann::json & j)` | Атомарно записывает JSON с отступом в 2 пробела: создаёт родительские каталоги, пишет во временный файл, уникальный для процесса и последовательности, и переименовывает его поверх `ruta`. Если переименование не удалось, удаляет временный файл и пишет непосредственно в целевой; если не удаётся открыть временный файл, ничего не записывает. |
| `nlohmann::json leerJson(const std::string & ruta)` | Считывает и разбирает JSON из `ruta`. Возвращает пустой объект, если файл не существует, содержимое не является объектом или разбор не удался; в последнем случае регистрирует диагностическое предупреждение. |
| `void leerCamaraEdicion(const nlohmann::json & ce,CamaraEdicion & out)` | Заполняет `out` из объекта JSON `camaraEdicion`, принимая только конечные числовые значения: позицию из 3 компонентов, поворот из 4, поле зрения от 1 до 179, ортографический размер больше 0.01 и проекцию 0 или 1. Помечает камеру как настроенную, только если позиция допустима. |
| `nlohmann::json camaraEdicionAJson(const CamaraEdicion & c)` | Преобразует `CamaraEdicion` в JSON-объект с `posicion`, `rotacion`, `fov`, `orthoSize` и `proyeccion`. |
| `nlohmann::json colorAJson(const ColorOpcional & c)` | Преобразует `ColorOpcional` в список JSON RGBA из четырёх чисел. |
| `bool jsonAColor(const nlohmann::json & j,ColorOpcional & out)` | Считывает цвет JSON `[r,g,b]` или `[r,g,b,a]`, ограничивает каждый канал диапазоном [0, 1] и задаёт его как пользовательский в `out`. Возвращает `false`, если это не список из 3 или 4 конечных чисел. |

## [`Configuracion/ConfigRendimiento.h`](../../FunshiEngineGL/src/Configuracion/ConfigRendimiento.h)

### `struct ConfigRendimiento`

Переключатели производительности проекта, сохраняемые в `Memory/Rendimiento.json`: профиль, параметры отрисовки, качество, тени и физика. Не зависит от OpenGL и GLFW, поэтому используется редактором, экспортированной игрой и CLI; при сохранении сохраняет неизвестные ключи файла, а `actual()` предоставляет глобальный экземпляр.

| Функция | Описание |
|---|---|
| `static const char * nombre(Perfil p)` | Возвращает имя профиля в нижнем регистре (`"bajo"`, `"medio"`, `"alto"` или `"personalizado"`). |
| `static bool perfilDesdeNombre(const std::string & n,Perfil & p)` | Преобразует имя `n` в `Perfil` и записывает его в `p`. Возвращает `false`, если имя не распознано. |
| `static const char * nombre(AnimacionFueraDeCamara a)` | Возвращает имя режима анимации вне камеры в нижнем регистре (`"normal"`, `"reducir"` или `"pausar"`). |
| `static bool animacionDesdeNombre(const std::string & n,AnimacionFueraDeCamara & a)` | Преобразует имя `n` в режим `AnimacionFueraDeCamara` и записывает его в `a`. Возвращает `false`, если имя не распознано. |
| `void aplicarPerfil(Perfil p)` | Применяет предустановленный профиль: настраивает минимальный размер в пикселях, смещение LOD, частицы по расстоянию, анимацию вне камеры, расстояние и разрешение теней и включает отсечение по frustum и расстоянию, инстансинг, статические пакеты, LOD и кэш теней. При `Personalizado` изменяет только профиль; физику никогда не изменяет. |
| `int validar()` | Ограничивает все значения их допустимыми диапазонами: расстояния, размеры, смещение LOD, разрешение импостера (степень двойки от 64 до 512), виды импостера (1, 4, 8 или 16), разрешение теней (степень двойки от 256 до 8192), частоту (Hz) и подшаги физики, количество слоёв и пары `noChocan` — упорядоченные, в диапазоне и без повторов. Возвращает количество исправленных значений. |
| `nlohmann::json aJson() const` | Сериализует конфигурацию в JSON поверх копии `original`, чтобы сохранить неизвестные ключи, записывая версию, профиль и группы `dibujado`, `calidad`, `sombras` и `fisica`. |
| `static ConfigRendimiento desdeJson(const nlohmann::json & j,std::string * error=nullptr)` | Строит конфигурацию из JSON, читая каждый известный ключ с его типом; значения неправильного типа игнорируются, а первая проблема записывается в `error`, если он не равен null. Сохраняет JSON в `original` и в конце вызывает `validar()`. |
| `static bool cargar(const std::string & ruta,ConfigRendimiento & salida,std::string * error=nullptr)` | Загружает конфигурацию из `ruta` в `salida`. Если файл не существует, оставляет значения по умолчанию и возвращает `true`; возвращает `false` с причиной в `error`, если файл не удаётся открыть или JSON недопустим. |
| `bool guardar(const std::string & ruta,std::string * error=nullptr) const` | Записывает конфигурацию в `ruta`, создавая родительские каталоги, через файл `.tmp`, который затем переименовывается поверх целевого. Возвращает `false` с причиной в `error`, если запись или замена не удались. |
| `static ConfigRendimiento & actual()` | Возвращает статический глобальный экземпляр настроек производительности, используемый работающим движком. |

### `enum ConfigRendimiento::Perfil`

Предустановленный профиль производительности: `Bajo`, `Medio`, `Alto` или `Personalizado` (значения настраиваются вручную).

### `enum ConfigRendimiento::AnimacionFueraDeCamara`

Поведение анимаций объектов вне камеры: `Normal` (обновляются всегда), `Reducir` (обновляются реже) или `Pausar`.

### `struct ConfigRendimiento::Dibujado`

Параметры отрисовки: отсечение по frustum, по расстоянию и по минимальному размеру в пикселях, отсечение задних граней, сортировка объектов, инстансинг, статические пакеты, окклюзия и разбиение мешей на кластеры с минимальным числом треугольников, запасом frustum и ближним радиусом постоянной загрузки.

### `struct ConfigRendimiento::Calidad`

Параметры качества: уровни детализации (LOD) со смещением и автоматической генерацией, импостеры для удалённых мешей с порогом, разрешением на ракурс и количеством ракурсов, сокращение частиц по расстоянию и поведение анимаций вне камеры.

### `struct ConfigRendimiento::Sombras`

Параметры теней: максимальное расстояние (0 означает использование значения каждого источника света), повторное использование статических карт теней и максимальное разрешение карты.

### `struct ConfigRendimiento::Fisica`

Параметры физики: частота симуляции в Гц, максимальное число подшагов, интерполяция, засыпание тел, невидимый пол на y = -1, упрощённая оболочка для больших `MallaCollider`, имена слоёв коллизий (до 32) и пары слоёв, которые не сталкиваются друг с другом.

| Функция | Описание |
|---|---|
| `std::uint32_t mascaraCapa(int capa) const` | Возвращает 32-битную маску слоёв, с которыми сталкивается `capa`: исходит из всех включённых и сбрасывает бит каждого слоя, образующего с ним пару в `noChocan`. |
| `bool chocan(int a,int b) const` | Возвращает `true`, если слои `a` и `b` сталкиваются друг с другом согласно `noChocan`. |
| `void fijarChocan(int a,int b,bool si)` | Определяет, сталкиваются ли слои `a` и `b`: удаляет пару из `noChocan` и, если `si` ложно, снова добавляет её в упорядоченном виде. |

## [`Configuracion/DimensionProyecto.h`](../../FunshiEngineGL/src/Configuracion/DimensionProyecto.h)

### `enum DimensionProyecto`

Размерность проекта, выбираемая при его создании: `DosD` (значение 2, плоскость XY с ортографической камерой) или `TresD` (значение 3, мир с глубиной). В JSON сохраняется целочисленное значение.

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `inline int dimensionProyectoAEntero(DimensionProyecto d)` | Возвращает сохраняемое целое значение размерности (2 или 3). |
| `inline DimensionProyecto dimensionProyectoDesdeEntero(int valor)` | Преобразует сохраняемое целое в `DimensionProyecto`: 2 даёт `DosD`, а любое другое значение — `TresD`. |

## [`Configuracion/EditorConfig.h`](../../FunshiEngineGL/src/Configuracion/EditorConfig.h)

### `class EditorConfig`

Конфигурация редактора в памяти. Объединяет в `Datos` общую конфигурацию и конфигурацию активного проекта, загружает и сохраняет их через `ConfigPersistence`, предоставляет в виде статических функций пути из `ProjectPaths` и управление проектами из `ProjectManager`, а также преобразует пути ассетов между абсолютными и относительными к папке `src` проекта.

| Функция | Описание |
|---|---|
| `static std::string directorioBaseDatos()` | Возвращает корневой каталог `FunshiEngine-DATA`; делегирует `ProjectPaths::directorioBase`. |
| `static std::string directorioProyecto(const std::string & nombreProyecto="Nuevo Proyecto")` | Возвращает корневой каталог проекта, разрешённый из реестра проектов или в `Proyects/`; делегирует `ProjectPaths::directorioProyecto`. |
| `static std::string directorioMemory(const std::string & nombreProyecto="Nuevo Proyecto")` | Возвращает каталог `Memory` проекта; делегирует `ProjectPaths::directorioMemory`. |
| `static std::string directorioSrc(const std::string & nombreProyecto="Nuevo Proyecto")` | Возвращает каталог проекта `src<Proyecto>`, корень обозревателя файлов; делегирует `ProjectPaths::directorioSrc`. |
| `static std::string nombreRaizSrc(const std::string & nombreProyecto="Nuevo Proyecto")` | Возвращает имя папки `src<Proyecto>`; делегирует `ProjectPaths::nombreRaizSrc`. |
| `static std::string rutaConfiguracionGeneral()` | Возвращает путь к `Configuraciones/Configuracion.json`; делегирует `ProjectPaths::rutaConfiguracionGeneral`. |
| `static std::string rutaConfiguracionProyecto(const std::string & nombreProyecto="Nuevo Proyecto")` | Возвращает путь к `Memory/ConfiguracionProyecto.json` проекта; делегирует `ProjectPaths::rutaConfiguracionProyecto`. |
| `static std::string directorioBinarios(const std::string & nombreProyecto="Nuevo Proyecto")` | Возвращает каталог `Memory/Binarios` проекта; делегирует `ProjectPaths::directorioBinarios`. |
| `static std::string rutaScenePrefijo(const std::string & nombreProyecto="Nuevo Proyecto")` | Возвращает префикс `Memory/Binarios/Scene` двоичных файлов сцены; делегирует `ProjectPaths::rutaScenePrefijo`. |
| `static std::string rutaSceneBBDD(const std::string & nombreProyecto="Nuevo Proyecto")` | Возвращает путь к `Memory/Binarios/SceneBBDDObjetos.txt`; делегирует `ProjectPaths::rutaSceneBBDD`. |
| `static std::string rutaSceneDir(const std::string & nombreProyecto="Nuevo Proyecto")` | Возвращает каталог `Memory/Binarios/Scene/` проекта; делегирует `ProjectPaths::rutaSceneDir`. |
| `static std::string rutaImguiIni(const std::string & nombreProyecto="Nuevo Proyecto")` | Возвращает путь к `imgui.ini` проекта внутри `Memory`; делегирует `ProjectPaths::rutaImguiIni`. |
| `static std::string directorioScripts(const std::string & nombreProyecto="Nuevo Proyecto")` | Возвращает каталог `Scripts` внутри `src<Proyecto>`; делегирует `ProjectPaths::directorioScripts`. |
| `static std::string directorioExportaciones()` | Возвращает каталог `Exportaciones` в `FunshiEngine-DATA`; делегирует `ProjectPaths::directorioExportaciones`. |
| `static std::string directorioExportacion(const std::string & nombreExportacion)` | Возвращает каталог конкретного экспорта внутри `Exportaciones`; делегирует `ProjectPaths::directorioExportacion`. |
| `static std::string directorioProyects()` | Возвращает каталог `Proyects` в `FunshiEngine-DATA`; делегирует `ProjectPaths::directorioProyects`. |
| `static std::string directorioConfiguraciones()` | Возвращает каталог `Configuraciones` в `FunshiEngine-DATA`; делегирует `ProjectPaths::directorioConfiguraciones`. |
| `static void asegurarEstructuraProyecto(const std::string & nombreProyecto="Nuevo Proyecto")` | Создаёт базовую структуру данных и структуру указанного проекта (`"Nuevo Proyecto"`, если имя пустое) через `ProjectManager`. |
| `static void asegurarEstructuraBase()` | Создаёт базовую структуру `FunshiEngine-DATA`, не создавая ни одного проекта; делегирует `ProjectManager::asegurarEstructuraBase`. |
| `static bool renombrarProyecto(const std::string & viejo,const std::string & nuevo)` | Переименовывает проект на диске; делегирует `ProjectManager::renombrarProyecto` и возвращает его результат. |
| `static bool eliminarProyecto(const std::string & nombre)` | Удаляет проект; делегирует `ProjectManager::eliminarProyecto` и возвращает его результат. |
| `static void fijarRaizAssets(const std::string & srcRoot)` | Задаёт корень ассетов, используемый для преобразования сохранённых путей в относительные и абсолютные. |
| `static void limpiarRaizAssets()` | Очищает корень ассетов, после чего пути перестают преобразовываться. |
| `static bool hayRaizAssets()` | Возвращает `true`, если корень ассетов задан. |
| `static const std::string & raizAssetsFijada()` | Возвращает заданный корень ассетов (пустой, если он не задан). |
| `static std::string relativizarRuta(const std::string & rutaAbsoluta)` | Преобразует абсолютный путь в относительный к корню ассетов, если он находится внутри него (пустая строка, если совпадает с корнем); в противном случае или если корень не задан, возвращает его без изменений. |
| `static std::string absolutizarRuta(const std::string & rutaGuardada)` | Преобразует сохранённый относительный путь в абсолютный, добавляя в начало корень ассетов; возвращает путь без изменений, если он пуст, уже абсолютный или корень не задан. |
| `static std::string reemplazarPrefijoRuta(const std::string & ruta,const std::string & anterior,const std::string & reemplazo)` | Если `ruta` находится под префиксом `anterior`, возвращает путь с этим префиксом, заменённым на `reemplazo`; возвращает пустую строку, если путь не находится под ним, если `anterior` пуст или если оба префикса равны. |
| `static std::string rutaPorDefecto()` | Возвращает путь к общей конфигурации, которая загружается при запуске без аргументов. |
| `static std::string directorioProyectoPorDefecto()` | Возвращает каталог `Memory` проекта `"Nuevo Proyecto"`. |
| `void cargar(const std::string & ruta)` | Загружает общую конфигурацию из `ruta` (или канонической), а затем конфигурацию проекта, оставшегося активным. |
| `void guardar(const std::string & ruta)` | Сохраняет общую конфигурацию в `ruta`, а конфигурацию активного проекта — по её каноническому пути. |
| `void guardarGeneral(const std::string & ruta="")` | Переносит общие поля `Datos` в `ConfigPersistence::General` и немедленно записывает их на диск; если глобальный профиль 3D имеет значения по умолчанию, а `atajosEditor` — нет, копирует его в профиль. Помечает отложенное сохранение как выполненное и регистрирует момент записи. |
| `void cargarGeneral(const std::string & ruta="")` | Загружает общую конфигурацию и копирует её поля в `Datos`, не затрагивая поля проекта; активный проект заменяется, только если в файле есть `ultimoProyecto`. |
| `void guardarProyecto(const std::string & nombreProyecto,const std::string & ruta="")` | Сохраняет конфигурацию проекта со слиянием с диском: включает открытую сцену в карту сцен, использует в качестве базы последнее прочитанное или записанное состояние того же пути для сохранения внешних изменений, принимает в `Datos` результат слияния и регистрирует его как новую базу. |
| `void cargarProyecto(const std::string & nombreProyecto,const std::string & ruta="")` | Загружает конфигурацию проекта и заменяет поля проекта в `Datos` (без слияния с предыдущим проектом). Запоминает прочитанные данные и путь как основу для последующих слияний. |
| `bool recargarProyectoExterno(const std::string & nombreProyecto,const std::string & ruta="")` | Перечитывает конфигурацию проекта с диска и принимает только внешне изменённые значения, которые не изменялись в редакторе, объединяя по ключу сцены, окна и моды. Если для этого пути нет базы, выполняет полную загрузку. Обновляет базу и возвращает `true`, если какие-либо данные изменились. |
| `void solicitarGuardadoGeneral(const std::string & ruta="")` | Помечает общую конфигурацию для сохранения в `ruta` и пытается немедленно её записать. |
| `void volcarGuardadoGeneral()` | Записывает общую конфигурацию, помеченную для сохранения, если с последней записи прошло не менее 250 мс; если ничего не помечено или интервал не прошёл, ничего не делает. |
| `const Datos & datos() const` | Возвращает константную ссылку на данные конфигурации. |
| `Datos & datos()` | Возвращает изменяемую ссылку на данные конфигурации. |
| `const MapaAtajosEditor & resolverAtajosActivos() const` | Возвращает активную карту сочетаний клавиш для текущего проекта в соответствии с назначенным ему профилем и его размерностью 2D или 3D. |
| `void restablecer()` | Сбрасывает данные к значениям по умолчанию и отбрасывает дисковую базу проекта. |

### `struct EditorConfig::Datos`

Данные конфигурации редактора: активный проект, язык, чувствительность камеры, общая громкость и масштаб интерфейса (общая часть), состояние гизмо, активная камера и камера редактирования, открытая сцена и состояние по сценам, размерность проекта и открытые панели (часть проекта), моды движка и проекта, внешний вид и сочетания клавиш.

### `struct EditorConfig::BaseProyectoDisco`

Копия полей проекта в том виде, в каком они в последний раз были прочитаны с диска или записаны на него, вместе с их путём; служит основой для определения того, что изменилось в редакторе и что изменилось извне при сохранении или перезагрузке.

## [`Configuracion/EditorConfig.cpp`](../../FunshiEngineGL/src/Configuracion/EditorConfig.cpp)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `std::string & raizAssets()` | Возвращает ссылку на статическую строку, хранящую корень ассетов активного проекта (папку `src<Proyecto>`), пустую, если корень не задан. |
| `bool esRutaAbsoluta(const std::string & ruta)` | Возвращает `true`, если путь начинается с `/` или `\` или с буквы диска, за которой следует `:`. |

## [`Configuracion/ProjectManager.h`](../../FunshiEngineGL/src/Configuracion/ProjectManager.h)

### `class ProjectManager`

Управление проектами на диске: создаёт базовую структуру `FunshiEngine-DATA`, обнаруживает, ищет, создаёт, переименовывает, удаляет и отвязывает проекты, поддерживая синхронизацию реестра `proyectos.json` и файла `.fnep` каждого проекта. Все функции статические.

| Функция | Описание |
|---|---|
| `static void asegurarEstructuraBase()` | Создаёт папки `Proyects`, `Configuraciones`, `Exportaciones` и `Mods`, перемещает в `Proyects` папки проектов, расположенные в корне данных, копирует `Configuracion.json` из корня в `Configuraciones`, если его там нет, синхронизирует `proyectos.json` с `Proyects` и генерирует `.fnep` для действительных проектов, у которых его нет. Может вызываться многократно. |
| `static std::vector<Proyecto> descubrirProyectos()` | Возвращает отсортированный по имени список проектов, существующих на диске, взятых сначала из `proyectos.json`, а затем из папок `Proyects`, без дубликатов по имени и отбрасывая недопустимые имена или начинающиеся с точки. |
| `static std::optional<Proyecto> buscarProyecto(const std::string & nombre)` | Ищет проект по имени, определяя его папку по реестру или `Proyects`; возвращает `std::nullopt`, если имя недопустимо или папка не существует. |
| `static bool crearProyecto(const std::string & nombre,const std::string & ubicacionPadre=std::string ())` | Создаёт или дополняет структуру проекта (`Memory/Binarios/Scene` и `src<nombre>`) в `ubicacionPadre` или в `Proyects`, регистрирует его в `proyectos.json` и обеспечивает наличие его `.fnep`. Возвращает `false`, если имя недопустимо или запись не удалась. |
| `static bool crearProyectoNuevo(const std::string & nombre,std::error_code & error,const std::string & ubicacionPadre=std::string ())` | Создаёт новый проект, эксклюзивно резервируя его папку (неудача, если она уже существует), создаёт `Memory/Binarios/Scene` и `src<nombre>`, регистрирует его, генерирует `.fnep` и записывает `Rendimiento.json` по умолчанию. При любой неудаче откатывает созданные папки и оставляет причину в `error` (`invalid_argument`, `file_exists` или `io_error`). |
| `static bool renombrarProyecto(const std::string & viejo,const std::string & nuevo)` | Переименовывает папку проекта внутри той же родительской папки вместе с её подпапкой `src<viejo>`, обновляет `proyectos.json` и заменяет `.fnep` файлом с новым именем. Возвращает `false`, если какое-либо имя недопустимо, источник не существует, цель уже существует или дисковая операция не удалась. |
| `static bool eliminarProyecto(const std::string & nombre)` | Рекурсивно удаляет папку проекта и удаляет его из `proyectos.json`; операцию нельзя отменить. Возвращает `false`, если имя недопустимо, папка не существует или удаление не удаётся. |
| `static bool desvincularProyecto(const std::string & nombre)` | Удаляет проект из `proyectos.json`, не удаляя его папку. Возвращает `false`, если имя недопустимо или запись реестра не удалась. |
| `static void migrarProyectosAntiguosEn(const std::string & base,const std::string & destino)` | Перемещает в `destino` каждую подпапку `base`, имя которой является допустимым именем проекта и которой ещё нет в `destino`; создаёт `destino`, если его нет. |
| `static void migrarProyectosAntiguos()` | Перемещает в `Proyects` папки проектов, находящиеся непосредственно в корне данных. |
| `static void migrarConfiguracionGlobal()` | Копирует `Configuracion.json` из корня данных в `Configuraciones`, если он там существует и ещё не существует в месте назначения. |
| `static bool crearEstructuraProyecto(const std::string & nombre)` | Создаёт папки проекта `Memory/Binarios/Scene` и `src<nombre>`; если у проекта нет `SceneBBDDObjetos.txt`, а в `Binarios` корня данных такой файл есть, копирует его вместе с папкой `Scene`. Возвращает `false`, если не удаётся создать какую-либо папку. |

### `struct ProjectManager::Proyecto`

Описание обнаруженного проекта: имя, путь к его папке, путь к его папке `src<nombre>` и признак действительности (существуют `Memory` и `src<nombre>`).

## [`Configuracion/ProjectManager.cpp`](../../FunshiEngineGL/src/Configuracion/ProjectManager.cpp)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `std::error_code makeEc()` | Возвращает пустой `std::error_code`. |
| `bool crearDirs(const std::string & path,std::error_code & ec)` | Создаёт `path` и его родительские каталоги; возвращает `true`, если ошибки не было, и оставляет ошибку в `ec`. |
| `bool existeDir(const std::string & path)` | Возвращает `true`, если `path` существует и является каталогом, не выбрасывая исключений. |

## [`Configuracion/ProjectPaths.h`](../../FunshiEngineGL/src/Configuracion/ProjectPaths.h)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `std::string elegirRaizDeDatos(const std::string & rutaOriginal,const std::string & rutaUsuario)` | Возвращает `rutaOriginal`, если он доступен для записи, иначе `rutaUsuario`, когда он не пуст и доступен для записи; если ни один не доступен, возвращает `rutaOriginal`. |
| `std::string directorioEjecutable()` | Возвращает каталог исполняемого файла с завершающим разделителем или пустую строку, если его не удаётся получить. |
| `std::string rutaEjecutable()` | Возвращает полный путь к исполняемому файлу процесса (`GetModuleFileNameA` в Windows, `/proc/self/exe` в Linux) или пустую строку, если получить его не удаётся. |
| `std::string directorioDatosPorUsuario()` | Возвращает папку пользовательских данных `FunshiEngineGL` или пустую строку, если у процесса нет пользовательских переменных окружения. |
| `void fijarNombreJuegoActual(const std::string & nombreJuego)` | Задаёт имя активной игры, используемое `directorioGuardadoJuego`, когда имя не передано. |
| `std::string directorioGuardadoJuego(const std::string & nombreJuego="")` | Возвращает папку сохранённых игр: `FUNSHI_SAVE_DIR`, если переменная определена, или `<base>/Saves/<nombre saneado>`, где базой является `FUNSHI_HOME`, `FUNSHI_DATA_DIR`, `FUNSHI_PROJECTS_DATA_DIR`, папка `home` установки Funshi Hub, пользовательская папка или корень данных, в этом порядке. |
| `std::string directorioFunshiHome()` | Возвращает общий корень `FUNSHI_HOME` экосистемы FunshiEngine, разрешённый в зависимости от окружения и платформы. |
| `std::string directorioBase()` | Возвращает корень `FunshiEngine-DATA`, где хранятся проекты, сцены и конфигурация, разрешаемый один раз за процесс. |
| `std::string directorioBaseOriginal()` | Возвращает путь `FunshiEngine-DATA` рядом с исполняемым файлом, независимо от того, является ли он выбранным корнем. |
| `bool datosEnRutaDeUsuario()` | Возвращает `true`, если разрешённый корень данных отличается от расположения рядом с исполняемым файлом. |
| `bool migrarDatosDesdeRutaOriginal(std::string & mensaje)` | Если корень данных не является расположением рядом с исполняемым файлом, копирует в него данные из этого расположения или, если оно пусто, из пользовательской папки `FunshiEngine-DATA`, только когда место назначения пусто. Возвращает `true` и текст для пользователя в `mensaje`, если что-то было скопировано; возвращает `false` с пустым `mensaje`, если копировать было нечего, или с ошибкой, если копирование не удалось. |
| `bool copiarArbolSiDestinoVacio(const std::string & origen,const std::string & destino,std::string & error)` | Рекурсивно копирует `origen` внутрь `destino`, сохраняя символические ссылки, только если `destino` не существует или пуст. Возвращает `false` с пустым `error`, если в месте назначения уже было содержимое, и `false` с причиной, если источник не является каталогом или копирование не удалось. |
| `std::string directorioProyects()` | Возвращает папку `Proyects` внутри корня данных. |
| `std::string directorioConfiguraciones()` | Возвращает папку `Configuraciones` внутри корня данных. |
| `std::string directorioExportaciones()` | Возвращает папку `Exportaciones` внутри корня данных. |
| `std::string directorioToolchains()` | Возвращает папку `Toolchains` внутри корня данных, где хранятся загруженные инструменты сборки. |
| `std::string rutaRegistroProyectos()` | Возвращает путь к реестру проектов `proyectos.json` внутри `Proyects`. |
| `std::string directorioProyectoEn(const std::string & ubicacionPadre,const std::string & nombreProyecto)` | Возвращает папку проекта `<ubicacionPadre>/<nombre>` или `Proyects/<nombre>`, если расположение пустое или его не удаётся нормализовать; использует `"Nuevo Proyecto"`, если имя пустое. |
| `std::string directorioProyecto(const std::string & nombreProyecto)` | Возвращает папку проекта, зарегистрированную в `proyectos.json`, или, если проект не зарегистрирован, `Proyects/<nombre>`; использует `"Nuevo Proyecto"`, если имя пустое. |
| `std::string directorioMemory(const std::string & nombreProyecto)` | Возвращает папку `Memory` проекта, содержащую его конфигурацию, сцены и индексы. |
| `std::string directorioBinarios(const std::string & nombreProyecto)` | Возвращает папку `Memory/Binarios` проекта. |
| `std::string nombreRaizSrc(const std::string & nombreProyecto)` | Возвращает имя папки ассетов проекта, `src<nombre>`, используя `"Nuevo Proyecto"`, если имя пусто. |
| `std::string directorioSrc(const std::string & nombreProyecto)` | Возвращает папку ассетов проекта `src<nombre>`, корень обозревателя файлов. |
| `std::string directorioScripts(const std::string & nombreProyecto)` | Возвращает папку `Scripts` внутри папки ассетов проекта. |
| `std::string rutaConfiguracionGeneral()` | Возвращает путь к общей конфигурации `Configuraciones/Configuracion.json`. |
| `std::string rutaConfiguracionProyecto(const std::string & nombreProyecto)` | Возвращает путь к конфигурации проекта `Memory/ConfiguracionProyecto.json`. |
| `std::string rutaScenePrefijo(const std::string & nombreProyecto)` | Возвращает префикс `Memory/Binarios/Scene` двоичных файлов сцены проекта. |
| `std::string rutaSceneBBDD(const std::string & nombreProyecto)` | Возвращает путь к `Memory/Binarios/SceneBBDDObjetos.txt` проекта. |
| `std::string rutaSceneDir(const std::string & nombreProyecto)` | Возвращает папку `Memory/Binarios/Scene/` проекта с завершающим разделителем. |
| `std::string rutaIndiceEscenas(const std::string & nombreProyecto)` | Возвращает путь к индексу сцен `Memory/Escenas.json` проекта. |
| `std::string rutaEscena(const std::string & nombreProyecto,const std::string & prefijoRelativo)` | Возвращает абсолютный путь к сцене по её префиксу относительно папки `Memory` проекта. |
| `std::string rutaImguiIni(const std::string & nombreProyecto)` | Возвращает путь к `imgui.ini` проекта внутри `Memory`. |
| `std::string directorioExportacion(const std::string & nombreExportacion)` | Возвращает папку конкретного экспорта внутри `Exportaciones`. |
| `bool esNombreValido(const std::string & nombre)` | Возвращает `true`, если имя не пусто, не содержит `/ \ : * ? " < > \|` и не является зарезервированным именем. |
| `std::string directorioMods()` | Возвращает глобальную папку модов движка, `Mods`, внутри корня данных. |
| `std::string directorioModsProyecto(const std::string & nombreProyecto)` | Возвращает папку `Mods` проекта. |

## [`Configuracion/ProjectPaths.cpp`](../../FunshiEngineGL/src/Configuracion/ProjectPaths.cpp)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `std::string exeDir()` | Возвращает каталог исполняемого файла с завершающим разделителем, полученный с помощью `GetModuleFileNameA` в Windows или `/proc/self/exe` в Linux; возвращает пустую строку, если его не удаётся определить. |
| `bool esReservado(const std::string & nombre)` | Возвращает `true`, если имя совпадает с зарезервированной папкой или файлом корня данных (`Proyects`, `Configuraciones`, `Exportaciones`, `Binarios`, `Memory`, `Mods`, `cache`, `Toolchains`, `logs` и другие) или начинается с `src`, за которым следуют другие символы. |
| `std::string directorioDatosUsuario()` | Возвращает папку пользовательских данных `FunshiEngineGL`: в `%APPDATA%` в Windows или в `$XDG_DATA_HOME` либо `~/.local/share` в Linux; пустую, если нет пользовательских переменных окружения. |
| `std::string funshiHomeResuelto()` | Разрешает корень `FUNSHI_HOME`: переменную окружения, если она определена (нормализованную к абсолютному пути), папку `home` версии, установленной Funshi Hub, если исполняемый файл находится в `<version>/motor` рядом с `version.json`, или `FunshiEngine` в `%LOCALAPPDATA%`/`%APPDATA%` в Windows или `$XDG_DATA_HOME`/`~/.local/share` в Linux. |
| `bool modoPortableActivado()` | Возвращает `true`, если рядом с исполняемым файлом существует файл-маркер `.funshi-portable`. |
| `bool esEscribible(const std::string & dir)` | Проверяет, можно ли писать в `dir`: создаёт каталог, если его нет, создаёт и удаляет тестовый файл. Возвращает `false`, если какой-либо шаг не удался. |
| `std::string baseOriginal()` | Возвращает путь `FunshiEngine-DATA` рядом с исполняемым файлом или относительно рабочего каталога, если каталог исполняемого файла неизвестен. |
| `std::string normalizarRutaAbsoluta(const std::string & ruta)` | Преобразует путь в абсолютный и лексически нормализованный; если он пуст или преобразование не удаётся, возвращает его без изменений. |
| `std::string baseResuelta()` | Однократно за процесс определяет корень `FunshiEngine-DATA` в следующем порядке: `FUNSHI_DATA_DIR` или `FUNSHI_PROJECTS_DATA_DIR`, `FUNSHI_HOME/FunshiEngine-DATA`, если переменная определена, папка рядом с исполняемым файлом в переносном режиме, корень экосистемы, если он доступен для записи, и, наконец, папка рядом с исполняемым файлом или пользовательская папка в зависимости от того, какая доступна для записи. |
| `std::string & nombreJuegoGuardado()` | Возвращает ссылку на статическую строку с именем активной игры, используемым для папки сохранений. |
| `std::string sanitizarNombreGuardado(const std::string & texto)` | Очищает имя для использования в качестве папки сохранений: сохраняет буквы, цифры, `-` и `_`, преобразует пробелы и точки в `_` и отбрасывает остальное. Возвращает `"Juego"`, если результат оказывается пустым. |

## [`Configuracion/Proyecto/ArchivoProyecto.h`](../../FunshiEngineGL/src/Configuracion/Proyecto/ArchivoProyecto.h)

### `struct ArchivoProyecto::Datos`

Содержимое файла проекта `.fnep`: имя проекта, версия формата и версия движка, который его записал.

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `std::string rutaDe(const std::string & nombreProyecto)` | Возвращает путь к файлу `.fnep` проекта: `<carpeta del proyecto>/<nombre>.fnep`. |
| `bool escribir(const std::string & ruta,const Datos & datos,std::string & error)` | Записывает `.fnep` в `ruta` с `formato`, `version`, `nombre` и `motor` (текущей версией движка, если `datos.motor` пусто) через `.tmp`, переименованный поверх целевого файла. Возвращает `false` с причиной в `error`, если запись или замена не удались. |
| `std::optional<Datos> leer(const std::string & ruta,std::string & error)` | Считывает и проверяет `.fnep`: файл должен существовать, не превышать максимальный размер, быть JSON с `formato`, равным `"fnep"`, поддерживаемой версией и допустимым именем проекта. Возвращает данные или `std::nullopt` с причиной в `error`. |
| `bool asegurar(const std::string & nombreProyecto,std::string & error)` | Создаёт `.fnep` проекта, если его ещё нет. Возвращает `true`, если он уже существовал или был записан, и `false` с причиной в `error`, если папки проекта не существует или запись не удалась. |
| `std::optional<std::string> resolverApertura(const std::string & rutaFnep,std::string & error)` | Проверяет `.fnep`, который требуется открыть: читает его, проверяет, что в его папке есть `Memory` и `src<nombre>` и что нет другого проекта с тем же именем, зарегистрированного в другой существующей папке, и регистрирует расположение в `proyectos.json`. Возвращает имя проекта или `std::nullopt` с причиной в `error`. |

## [`Configuracion/Proyecto/ArchivoProyecto.cpp`](../../FunshiEngineGL/src/Configuracion/Proyecto/ArchivoProyecto.cpp)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `bool mismaRuta(const fs::path & a,const fs::path & b)` | Возвращает `true`, если два пути указывают на одно и то же место, сравнивая их канонические формы (`weakly_canonical`); если канонизировать их не удаётся, сравнивает их лексически нормализованные формы. |

## [`Configuracion/Proyecto/ImportarProyecto.h`](../../FunshiEngineGL/src/Configuracion/Proyecto/ImportarProyecto.h)

### `enum ImportarProyecto::Problema`

Результат анализа или импорта проекта: `Ninguno`, `NoExiste` (путь не существует), `NoEsProyecto` (отсутствуют `Memory` и `src<Nombre>`), `YaEstaEnProyectos`, `NombreInvalido`, `NombreRepetido` или `ErrorCopia` (ошибка диска при копировании или переименовании).

### `struct ImportarProyecto::Origen`

Исходный проект, проанализированный для импорта или привязки: обнаруженная проблема, нормализованная папка, имя проекта (имя его папки `src<Nombre>`) и версия движка, указанная в его `.fnep`, если есть.

| Функция | Описание |
|---|---|
| `bool valido() const` | Возвращает `true`, если анализ не обнаружил ни одной проблемы. |

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `Origen analizar(const std::string & ruta,const std::string & raizProyectos)` | Анализирует папку проекта или её `.fnep`: проверяет её существование, берёт имя папки или `.fnep` в зависимости от того, что содержит `src<Nombre>` и `Memory`, и отмечает `YaEstaEnProyectos`, если она находится внутри `raizProyectos`. Возвращает `Origen` с обнаруженной проблемой. |
| `Origen analizar(const std::string & ruta)` | Анализирует указанную папку или `.fnep`, используя в качестве корня проектов папку `Proyects` корня данных. |
| `Origen analizarParaRegistro(const std::string & ruta,const std::string & rutaRegistro=std::string ())` | Анализирует папку без проверки корня проектов и отмечает `YaEstaEnProyectos`, если эта папка уже зарегистрирована в реестре `rutaRegistro`. |
| `Problema validarNombre(const std::string & nombre,const std::string & raizProyectos)` | Проверяет целевое имя импорта: `NombreInvalido`, если оно недопустимо или начинается с точки, `NombreRepetido`, если в `raizProyectos` уже есть запись с этим именем, и `Ninguno` в остальных случаях. |
| `Problema importar(const Origen & origen,const std::string & nombreDestino,const std::string & raizProyectos)` | Импортирует копию проекта в `raizProyectos`: копирует папку во временную скрытую папку (ссылки копируются как ссылки), переименовывает `src<Origen>`, если имя меняется, оставляет единственный `.fnep` с целевым именем и лишь в конце переименовывает её в целевую. При любой ошибке удаляет временную папку и возвращает проблему. |
| `Problema importar(const Origen & origen,const std::string & nombreDestino)` | Импортирует копию проекта с указанным именем в `Proyects` и регистрирует её в `proyectos.json`; делегирует `importarEn`. |
| `Problema importarEn(const Origen & origen,const std::string & nombreDestino,const std::string & ubicacionDestino,const std::string & rutaRegistro=std::string ())` | Импортирует копию проекта в `ubicacionDestino` (или в `Proyects`, если он пуст) и регистрирует её в реестре `rutaRegistro`. Возвращает `NombreRepetido`, если проект с таким именем уже зарегистрирован в существующей папке, либо проблему копирования или регистрации. |
| `Problema vincular(const Origen & origen,const std::string & nombreDestino,const std::string & rutaRegistro=std::string ())` | Регистрирует проект в его текущем расположении без копирования; если целевое имя отличается, переименовывает на месте `src<Nombre>` и заменяет `.fnep`. Возвращает `YaEstaEnProyectos`, если папка уже зарегистрирована, `NombreRepetido`, если имя занято, или `ErrorCopia`, если дисковая операция не удалась. |

## [`Configuracion/Proyecto/ImportarProyecto.cpp`](../../FunshiEngineGL/src/Configuracion/Proyecto/ImportarProyecto.cpp)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `bool esDirectorio(const fs::path & p)` | Возвращает `true`, если путь является существующим каталогом, не выбрасывая исключений. |
| `bool tieneEstructura(const fs::path & carpeta,const std::string & nombre)` | Возвращает `true`, если имя не пустое и папка содержит подпапки `Memory` и `src<nombre>`. |
| `fs::path normalizada(const fs::path & p)` | Возвращает канонический путь (`weakly_canonical`) или, при неудаче, абсолютный лексически нормализованный путь. |
| `bool estaDentroDe(const fs::path & p,const fs::path & raiz)` | Возвращает `true`, если нормализованный путь `p` находится внутри `raiz` или совпадает с ним при покомпонентном сравнении. |
| `bool leerFnep(const fs::path & carpeta,ArchivoProyecto::Datos & datos)` | Ищет в папке читаемый `.fnep`, сначала `<nombre de carpeta>.fnep`, затем любой другой с этим расширением, и помещает его содержимое в `datos`. Возвращает `false`, если ни одного допустимого не найдено. |
| `void borrarSinError(const fs::path & p)` | Рекурсивно удаляет путь, игнорируя любые ошибки. |

## [`Configuracion/Proyecto/RegistroProyectos.h`](../../FunshiEngineGL/src/Configuracion/Proyecto/RegistroProyectos.h)

### `struct RegistroProyectos::Entrada`

Запись реестра проектов: имя, нормализованный путь к его папке и метка времени в миллисекундах последнего открытия или создания (0, если проект никогда не открывался из редактора).

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `std::string rutaPorDefecto()` | Возвращает путь к реестру по умолчанию, `Proyects/proyectos.json`. |
| `std::string normalizarRuta(const std::string & ruta)` | Нормализует путь для сравнения и хранения: каноническая форма или, при неудаче, абсолютная лексически нормализованная, без завершающего разделителя. Возвращает пустую строку, если вход пуст. |
| `bool mismosNombres(const std::string & a,const std::string & b)` | Сравнивает два имени проекта: без учёта регистра в Windows и точно в остальных системах. |
| `bool mismasRutas(const std::string & a,const std::string & b)` | Возвращает `true`, если два нормализованных пути совпадают (без учёта регистра в Windows); возвращает `false`, если какой-либо из них оказывается пустым. |
| `std::vector<Entrada> leer(const std::string & rutaArchivo=std::string ())` | Возвращает записи реестра проектов, используя кэш, если файл не изменился. |
| `bool guardar(const std::vector<Entrada> & entradas,std::string & error,const std::string & rutaArchivo=std::string ())` | Атомарно записывает реестр (временный файл и переименование), отбрасывая недопустимые записи, нормализуя пути, удаляя дубликаты по имени и сортируя по имени, и обновляет кэш под mutex. Возвращает `false` с причиной в `error`, если не удаётся создать папку, записать или заменить файл. |
| `std::optional<std::string> buscarRuta(const std::string & nombre,const std::string & rutaArchivo=std::string ())` | Возвращает зарегистрированный путь проекта с этим именем или `std::nullopt`, если имя пустое или не зарегистрировано. |
| `std::optional<Entrada> buscarPorRuta(const std::string & rutaCarpeta,const std::string & rutaArchivo=std::string ())` | Возвращает запись, каталог которой совпадает с `rutaCarpeta`, или `std::nullopt`, если такой нет. |
| `bool registrar(const std::string & nombre,const std::string & rutaCarpeta,std::string & error,const std::string & rutaArchivo=std::string ())` | Добавляет или обновляет запись проекта с нормализованным путём и сохраняет реестр; если запись уже была такой же и файл существует, ничего не записывает. Возвращает `false` с причиной в `error`, если имя или путь недопустимы либо запись не удалась. |
| `bool eliminar(const std::string & nombre,std::string & error,const std::string & rutaArchivo=std::string ())` | Удаляет из реестра запись с этим именем и сохраняет реестр. Возвращает `true` без записи, если имя пустое или не было зарегистрировано. |
| `bool renombrar(const std::string & viejo,const std::string & nuevo,const std::string & rutaNueva,std::string & error,const std::string & rutaArchivo=std::string ())` | Изменяет имя и путь записи `viejo` на `nuevo` и `rutaNueva` (или добавляет запись, если её не было) и сохраняет реестр. Возвращает `false`, если параметры недопустимы или запись не удалась. |
| `bool sincronizarConCarpeta(const std::string & raizProyects,std::string & error,const std::string & rutaArchivo=std::string ())` | Добавляет в реестр подпапки `raizProyects` с допустимым именем, которые не зарегистрированы, и сохраняет его, если были изменения или файл не существовал. Возвращает `false` с причиной в `error`, если запись не удалась. |
| `bool marcarAcceso(const std::string & nombre,std::string & error,const std::string & rutaArchivo=std::string ())` | Помечает проект как открытый сейчас с отметкой времени, строго большей любой другой в реестре; если он не зарегистрирован и используется реестр по умолчанию, добавляет его, если его папка существует. Возвращает `false`, если имя недопустимо, проект не найден или запись не удалась. |
| `std::vector<std::string> recientes(std::size_t limite=4,const std::string & priorizado=std::string (),const std::string & rutaArchivo=std::string ())` | Возвращает до `limite` имён когда-либо открывавшихся проектов, упорядоченных от самого недавнего доступа к самому давнему; если `priorizado` зарегистрирован, он идёт первым. |
| `void invalidarCache()` | Очищает кэш реестра под mutex, чтобы принудительно перечитать файл. |

## [`Configuracion/Proyecto/RegistroProyectos.cpp`](../../FunshiEngineGL/src/Configuracion/Proyecto/RegistroProyectos.cpp)

### `struct RegistroProyectos::(анонимное)::CacheArchivo`

Кэш в памяти реестра проектов: путь к файлу, признак его существования, дата изменения, размер, прочитанные записи и действительность.

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `std::mutex & mutexCache()` | Возвращает статический mutex, защищающий кэш реестра проектов. |
| `CacheArchivo & cache()` | Возвращает единственный статический экземпляр кэша реестра проектов. |
| `std::string resolverRutaArchivo(const std::string & rutaArchivo)` | Возвращает `rutaArchivo` или путь по умолчанию к `proyectos.json`, если он пуст. |
| `std::string quitarBarraFinal(std::string s)` | Удаляет завершающие разделители `/` и `\` из пути, сохраняя корень (`/` или, в Windows, `C:\`). |
| `std::vector<Entrada> parsearDesdeDisco(const std::string & ruta)` | Считывает `proyectos.json` без кэша: проверяет формат и версию и возвращает записи с допустимым именем и нормализованным путём, объединяя дубликаты по имени (сохраняется последний путь и наибольший `ultimoAcceso`), отсортированные по имени. Возвращает пустой список, если файл отсутствует или недопустим. |
| `std::vector<Entrada> leerConCache(const std::string & rutaArchivo)` | Возвращает записи реестра, используя кэш, если путь, существование, дата изменения и размер файла не изменились; иначе перечитывает его. Захватывает mutex кэша. |

## [`Configuracion/ProyectoInicial.h`](../../FunshiEngineGL/src/Configuracion/ProyectoInicial.h)

### `struct ProyectoInicial::Resolucion`

Результат выбора начального проекта при запуске редактора: имя открываемого проекта (пустое, если нужно показать меню для выбора или создания проекта) и признак первого запуска (общая конфигурация отсутствует).

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `inline Resolucion resolver(const std::string & nombrePersistido,const std::string & proyectoCLI,bool hayConfigGeneral)` | Определяет начальный проект: если проект передан в командной строке, использует его и отменяет первый запуск; иначе оставляет имя пустым, чтобы показывалось меню, не используя `nombrePersistido`. Отмечает первый запуск, когда нет общей конфигурации. |

## [`Configuracion/RutasLog.h`](../../FunshiEngineGL/src/Configuracion/RutasLog.h)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `inline std::vector<std::string> candidatas(const std::string & raizDatos,const std::string & dirEjecutable,const std::string & dirTemp)` | Возвращает по порядку и без дубликатов папки `logs` — кандидаты для записи реестров: под корнем данных, под каталогом исполняемого файла и под `<dirTemp>/FunshiEngineGL`, пропуская пустые базовые пути. |

## [`Configuracion/TemasGuardados.h`](../../FunshiEngineGL/src/Configuracion/TemasGuardados.h)

### `struct TemasGuardados::Tema`

Тема внешнего вида, сохранённая пользователем: отображаемое имя и связанный профиль `Apariencia`.

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `std::string carpetaPorDefecto()` | Возвращает папку по умолчанию для сохранённых тем, `Configuraciones/Temas`. |
| `std::string nombreArchivo(const std::string & nombre)` | Преобразует имя темы в имя файла `<nombre>.json`, удаляя управляющие символы и символы, недопустимые в путях, и обрезая пробелы и точки по краям. Возвращает пустую строку, если ничего не остаётся. |
| `nlohmann::json aJson(const std::string & nombre,const Apariencia & ap)` | Сериализует тему в JSON с `version`, `nombre` и `apariencia` (в том же формате, что и общая конфигурация, без `radioDifuminado`). |
| `bool desdeJson(const nlohmann::json & j,const Apariencia & base,Tema & out,std::string & error)` | Строит тему из JSON: требует целочисленную версию, не превышающую поддерживаемую, и объект `apariencia`. Отсутствующие поля получают значения из `base`, пользовательские цвета заменяются целиком, а `radioDifuminado` сохраняется из `base`. Возвращает `false` с причиной в `error`, если JSON недопустим. |
| `std::vector<Tema> listar(const std::string & carpeta,const Apariencia & base)` | Возвращает читаемые темы `.json` папки, отсортированные по имени; темы без имени получают имя файла, а недопустимые пропускаются. |
| `bool guardar(const std::string & carpeta,const std::string & nombre,const Apariencia & ap,std::string & error)` | Сохраняет оформление как тему в `<carpeta>/<nombre>.json`. Возвращает `false` с причиной в `error`, если имя оказывается пустым или запись не удалась. |
| `bool eliminar(const std::string & carpeta,const std::string & nombre)` | Удаляет файл темы с этим именем в папке. Возвращает `true`, только если файл существовал и был удалён. |
| `bool exportar(const std::string & ruta,const std::string & nombre,const Apariencia & ap,std::string & error)` | Записывает оформление как тему по указанному пути для обмена. Возвращает `false` с причиной в `error`, если запись не удалась. |
| `bool importar(const std::string & ruta,const Apariencia & base,Tema & out,std::string & error)` | Считывает тему из указанного пути, заполняя отсутствующие поля значениями из `base`. Возвращает `false` с причиной в `error`, если её не удаётся прочитать или она не является допустимой темой. |

## [`Configuracion/TemasGuardados.cpp`](../../FunshiEngineGL/src/Configuracion/TemasGuardados.cpp)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `bool escribir(const std::string & ruta,const nlohmann::json & j,std::string & error)` | Записывает JSON с отступом в 2 пробела в `ruta`, создавая родительские каталоги. Возвращает `false` с причиной в `error`, если не удаётся открыть или записать файл. |
| `bool leer(const std::string & ruta,nlohmann::json & j,std::string & error)` | Считывает и разбирает JSON из `ruta` в `j`. Возвращает `false` с причиной в `error`, если не удаётся открыть файл или содержимое не является допустимым JSON. |

## [`Configuracion/UbicacionMotor.h`](../../FunshiEngineGL/src/Configuracion/UbicacionMotor.h)

### `struct UbicacionMotor::Datos`

Местоположение редактора, опубликованное для других инструментов: корень `FunshiEngine-DATA` и путь к исполняемому файлу.

### `struct UbicacionMotor::RegistroHerramienta`

Запись инструмента экосистемы FunshiEngine, сохраняемая в `registry/<tool>.json`: идентификатор (`engine`, `cli`, `assets`, `ai` или `mcp`), версия, исполняемый файл, корень данных, команда запуска с аргументами и транспорт (например, `stdio`).

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `std::string archivoPorDefecto()` | Возвращает путь к `ubicacion-motor.json` в пользовательской папке данных или пустую строку, если пользовательской папки нет. |
| `std::string directorioRegistro()` | Возвращает папку `registry` внутри `FUNSHI_HOME` или пустую строку, если её не удаётся разрешить. |
| `std::string archivoRegistroHerramienta(const std::string & tool)` | Возвращает путь `registry/<tool>.json` к записи инструмента или пустую строку, если имя пустое или папки реестра нет. |
| `bool anotar(const std::string & archivo,const Datos & datos,std::string & error)` | Атомарно записывает в `archivo` версию, нормализованный корень данных и исполняемый файл. Возвращает `false` с причиной в `error`, если отсутствует файл или корень либо запись не удалась. |
| `bool leer(const std::string & archivo,Datos & datos)` | Считывает расположение редактора, принимая ключи `dataDir` или `raizDatos` и `executable` или `ejecutable`. Возвращает `false`, если файл не существует, не является объектом JSON, не содержит корня или корень не является существующим каталогом; в этом случае `datos` не изменяется. |
| `bool anotarHerramienta(const std::string & archivo,const RegistroHerramienta & reg,std::string & error)` | Атомарно записывает запись инструмента с `schemaVersion`, `tool` и непустыми необязательными полями (`version`, `executable`, `dataDir`, `command`, `args`, `transport`). Возвращает `false` с причиной в `error`, если отсутствует файл или инструмент либо запись не удалась. |
| `bool leerHerramienta(const std::string & archivo,RegistroHerramienta & reg)` | Считывает запись об инструменте; требует ключ `tool` и берёт остальные поля, если они ожидаемого типа. Возвращает `false`, не изменяя `reg`, если файл не существует или недопустим. |
| `bool anotarEsteProceso(std::string & error)` | Публикует местоположение текущего процесса: записывает `registry/engine.json` с версией, исполняемым файлом и корнем данных и `ubicacion-motor.json` в пользовательскую папку. Возвращает `true`, если хотя бы одна запись прошла успешно; иначе оставляет ошибку в `error`. |

## [`Configuracion/UbicacionMotor.cpp`](../../FunshiEngineGL/src/Configuracion/UbicacionMotor.cpp)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `bool escribirJsonAtomico(const std::string & archivo,const nlohmann::json & j,std::string & error)` | Атомарно записывает JSON в `archivo`: создаёт родительские каталоги, пишет в `.tmp` и переименовывает его; если переименование не удалось, удаляет целевой файл и повторяет попытку. Возвращает `false` с причиной в `error` в случае неудачи. |
