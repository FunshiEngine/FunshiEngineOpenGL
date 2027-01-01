# Справочник API — Inspeccion

[Español](Inspeccion.md) · [English](Inspeccion.en.md) · [Português](Inspeccion.pt.md) · **Русский** · [Deutsch](Inspeccion.de.md) · [日本語](Inspeccion.ja.md)

API для инспекции и редактирования сцен без графического интерфейса, используемый CLI и тестами без окна. Определяет контракт `IApiEscena` с представлениями объектов, компонентов и переменных, его реализацию на основе реестра сцены и менеджера команд редактора (так что каждое изменение можно отменить), каталог читаемых и записываемых свойств каждого типа компонента и преобразование между значениями и текстом.

Каждый файл `FunshiEngineGL/src/` приводится со своими классами, структурами, объединениями и перечислениями; под каждым типом — таблица со всеми его функциями-членами. Функции, не принадлежащие типу (свободные, уровня пространства имён или внутренние для файла), перечислены в конце каждого файла.

## [`Inspeccion/ApiEscena.h`](../../FunshiEngineGL/src/Inspeccion/ApiEscena.h)

### `struct MotorInspeccion::FiltroObjetos`

Комбинируемый фильтр для перечисления объектов сцены: тип компонента (каноническое имя или псевдоним), точный тег, точное или частичное имя, точный id, тип объекта и ограничение количества результатов (0 — без ограничения). Пустые поля не фильтруют.

### `struct MotorInspeccion::VistaObjeto`

Сводка объекта сцены: id, имя, тег, тип объекта, id родителя (0 для корня), глобальная и локальная позиции и количество компонентов.

### `struct MotorInspeccion::VistaVariable`

Переменная компонента, предоставляемая API: имя, имя типа значения и текущее значение в текстовом виде.

### `struct MotorInspeccion::VistaComponente`

Компонент объекта, предоставляемый API: канонический тип, читаемая подпись и список переменных с их значениями.

### `class MotorInspeccion::IApiEscena`

Публичный интерфейс для инспекции и изменения сцены без GUI: перечисление и запрос объектов, чтение компонентов и переменных, создание объектов, изменение тегов, добавление и удаление компонентов, присвоение переменных из текста, запрос позиций и сохранение или загрузка сцены. Реализуется `InspeccionEscena`; изменяющие методы возвращают `false` с причиной в `error`, не оставляя изменений в незавершённом состоянии.

| Функция | Описание |
|---|---|
| `virtual ~IApiEscena() = default` | Виртуальный деструктор по умолчанию. |
| `virtual std::vector<VistaObjeto> listarObjetos(const FiltroObjetos & filtro) = 0` | Чисто виртуальный метод: возвращает представления объектов сцены, удовлетворяющих `filtro`. |
| `virtual std::optional<VistaObjeto> objetoPorId(int id) = 0` | Чисто виртуальный метод: возвращает представление объекта с заданным id или `std::nullopt`, если его нет. |
| `virtual std::vector<VistaComponente> componentesDe(int idObjeto) = 0` | Чисто виртуальный метод: возвращает компоненты объекта с их переменными и значениями; при id 0 возвращает свойства сцены, а если объект не существует — пустой список. |
| `virtual std::vector<std::string> tiposDeComponente() = 0` | Чисто виртуальный метод: возвращает канонические имена типов компонентов, которые можно добавить. |
| `virtual bool crearObjeto(const std::string & nombre,int idPadre,int & idCreado,std::string & error) = 0` | Чисто виртуальный метод: создаёт простой объект с `nombre` под `idPadre` (0 для корня) и помещает его id в `idCreado`. |
| `virtual bool establecerEtiqueta(int idObjeto,const std::string & etiqueta,std::string & error) = 0` | Чисто виртуальный метод: задаёт тег объекта. |
| `virtual bool crearComponente(int idObjeto,const std::string & tipo,std::string & error) = 0` | Чисто виртуальный метод: добавляет к объекту компонент указанного типа с соблюдением предварительных условий каталога компонентов. |
| `virtual bool quitarComponente(int idObjeto,const std::string & tipo,std::string & error) = 0` | Чисто виртуальный метод: удаляет у объекта компонент указанного типа. |
| `virtual bool asignarVariable(int idObjeto,const std::string & tipoComponente,const std::string & variable,const std::string & valor,std::string & error) = 0` | Чисто виртуальный метод: записывает переменную компонента по её значению в текстовом виде; при id 0 записывает свойство сцены. |
| `virtual bool posicionGlobal(int idObjeto,std::array<float,3> & xyz) = 0` | Чисто виртуальный метод: получает в `xyz` глобальную позицию объекта. |
| `virtual bool guardarEscena(const std::string & prefijo,std::string & error) = 0` | Чисто виртуальный метод: сохраняет сцену с заданным префиксом пути (индекс `<prefijo>BBDDObjetos.txt` и бинарные файлы в папке `<prefijo>/`). |
| `virtual bool cargarEscena(const std::string & prefijo,std::string & error) = 0` | Чисто виртуальный метод: загружает сцену, сохранённую с заданным префиксом пути. |
| `virtual int version() const = 0` | Чисто виртуальный метод: возвращает версию контракта API. |

## [`Inspeccion/InspeccionEscena.h`](../../FunshiEngineGL/src/Inspeccion/InspeccionEscena.h)

### `class MotorInspeccion::InspeccionEscena`

Реализация `IApiEscena` поверх внедрённых `SceneRegistry`, `EditorController` и `SceneSerializer`, которая ничего не создаёт и не уничтожает. Изменения выполняются как команды в менеджере редактора, и реализация не зависит ни от GUI, ни от графического стека.

| Функция | Описание |
|---|---|
| `InspeccionEscena(SceneRegistry * escena,EditorController * editor,SceneSerializer * serializador=nullptr)` | Сохраняет указатели на сцену, контроллер редактора и сериализатор (последний необязателен). |
| `~InspeccionEscena() override = default` | Деструктор по умолчанию: не освобождает внедрённые зависимости. |
| `std::vector<VistaObjeto> listarObjetos(const FiltroObjetos & filtro) override` | Обходит объекты сцены после обновления их представления и возвращает те, что удовлетворяют фильтру по id, тегу, имени, типу объекта и компоненту, до указанного предела. Возвращает пустой список, если сцены нет или тип компонента не существует. |
| `std::optional<VistaObjeto> objetoPorId(int id) override` | Возвращает представление объекта с заданным id или `std::nullopt`, если его нет. |
| `std::vector<VistaComponente> componentesDe(int idObjeto) override` | Возвращает каждый компонент объекта (или корня при id 0, только помеченные как исключительные для корня) с его меткой из каталога и переменными, прочитанными в текст согласно `CatalogoPropiedades`. Возвращает пустой список, если объект не существует или не имеет компонентов. |
| `std::vector<std::string> tiposDeComponente() override` | Возвращает канонические имена всех дескрипторов `CatalogoComponentes`. |
| `bool crearObjeto(const std::string & nombre,int idPadre,int & idCreado,std::string & error) override` | Создаёт простой объект с помощью `GameObjectFactory` и добавляет его в сцену под указанным родителем через `CrearObjetoComando`; помещает id в `idCreado`. Возвращает `false`, если нет сцены или редактора, родитель не существует или создание не дало допустимого id. |
| `bool establecerEtiqueta(int idObjeto,const std::string & etiqueta,std::string & error) override` | Задаёт тег объекта через `EstablecerTagComando`. Возвращает `false`, если объект или редактор не существуют. |
| `bool crearComponente(int idObjeto,const std::string & tipo,std::string & error) override` | Создаёт компонент указанного типа и добавляет его с помощью `AgregarComponenteComando`. Возвращает `false`, если объект или тип не существуют, компонент исключителен для корня, у объекта уже есть этот компонент или коллайдер, предварительное условие не выполнено или создание не удалось. |
| `bool quitarComponente(int idObjeto,const std::string & tipo,std::string & error) override` | Удаляет компонент указанного типа с помощью `QuitarComponenteComando`. Возвращает `false`, если объекта или типа нет, у объекта нет такого компонента или компонент допустим только для корня. |
| `bool asignarVariable(int idObjeto,const std::string & tipoComponente,const std::string & variable,const std::string & valor,std::string & error) override` | Проверяет текст по свойству каталога и применяет значение с помощью `AjustarVariableComando`. Возвращает `false`, если объект, компонент или переменная не существуют, если при id 0 компонент не относится к сцене, если текст недопустим или компонент отклоняет значение. |
| `bool posicionGlobal(int idObjeto,std::array<float,3> & xyz) override` | Копирует в `xyz` перенос глобального преобразования объекта. Возвращает `false`, если объекта нет или у него нет глобального преобразования. |
| `bool guardarEscena(const std::string & prefijo,std::string & error) override` | Создаёт папку `prefijo`, сохраняет сцену сериализатором и проверяет, что индекс был записан. Возвращает `false`, если сериализатора нет либо не удалось создать папку или сохранить. |
| `bool cargarEscena(const std::string & prefijo,std::string & error) override` | Загружает сцену из `<prefijo>BBDDObjetos.txt` и папки `prefijo` с помощью сериализатора. Возвращает `false`, если сериализатора нет, индекс не существует или загрузка не удалась. |
| `int version() const override` | Возвращает `versionApiEscena`. |
| `GameObject * objetoPorIdInterno(int id) const` | Возвращает объект сцены с заданным id или `nullptr`, если сцены нет или id не положителен. |
| `GameObject * raizSiEsEscena(int id) const` | Возвращает корень сцены, если `id` равен 0 и сцена есть; иначе `nullptr`. |
| `VistaObjeto vistaDe(GameObject * objeto) const` | Создаёт `VistaObjeto` объекта: id, имя, тег, тип объекта, id родителя, локальную и глобальную позиции и количество компонентов. |
| `std::string canonicalizarTipo(const std::string & tipo) const` | Возвращает каноническое имя типа компонента, разрешая псевдонимы `CatalogoComponentes`, или пустую строку, если тип не существует. |

## [`Inspeccion/InspeccionEscena.cpp`](../../FunshiEngineGL/src/Inspeccion/InspeccionEscena.cpp)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `std::string minusculas(const std::string & texto)` | Возвращает копию `texto`, приведённую к нижнему регистру через `std::tolower`. |
| `bool coincideNombre(const std::string & texto,const std::string & patron,bool parcial)` | Сравнивает имя с шаблоном без учёта регистра: точное равенство или, если `parcial` истинно, вхождение шаблона в текст. |

## [`Inspeccion/PropiedadesComponentes.h`](../../FunshiEngineGL/src/Inspeccion/PropiedadesComponentes.h)

### `struct MotorInspeccion::DefPropiedad`

Переменная компонента, доступная через API: стабильное имя, подпись, `TipoValor`, допустимые значения для перечислений, функции чтения в текст, проверки текста и записи через публичные getter-ы и setter-ы компонента, необязательный диапазон и значение по умолчанию в текстовом виде.

### `class MotorInspeccion::CatalogoPropiedades`

Каталог-singleton переменных, предоставляемых каждым типом компонента, индексированный по каноническому имени. Это источник, к которому обращаются `InspeccionEscena` и CLI для чтения и записи переменных.

| Функция | Описание |
|---|---|
| `static const CatalogoPropiedades & instancia()` | Возвращает единственный экземпляр каталога, создаваемый при первом использовании. |
| `const std::vector<DefPropiedad> * de(const std::string & tipo) const` | Возвращает свойства указанного типа компонента или `nullptr`, если этот тип не предоставляет переменных. |
| `const DefPropiedad * buscar(const std::string & tipo,const std::string & variable) const` | Ищет в типе компонента свойство, имя которого совпадает с `variable` без учёта регистра. Возвращает `nullptr`, если тип или переменная не существуют. |
| `const std::vector<std::string> & tipos() const` | Возвращает типы компонентов, предоставляющие переменные, в алфавитном порядке. |
| `CatalogoPropiedades()` | Регистрирует свойства всех семейств компонентов (сцена, физика, рендеринг, интерфейс и эффекты) и упорядочивает список типов по алфавиту. |
| `void registrar(const std::string & tipo,std::vector<DefPropiedad> propiedades)` | Связывает список свойств с типом компонента; если список пуст, ничего не регистрирует. |
| `void registrarEscena()` | Регистрирует свойства компонентов сцены: `Transform`, `Light`, `CameraComponent`, `Color`, `Grid`, `Skybox` и `PropiedadesEscena`. |
| `void registrarFisica()` | Регистрирует свойства `RigidBody` и коллайдеров (`EsfereCollider`, `CubeCollider`, `CapsuleCollider`, `MallaCollider`, `TilemapCollider` и `TerrenoCollider`), последних — вместе с их общими визуальными свойствами. |
| `void registrarRender()` | Регистрирует свойства компонентов рендеринга и анимации: `Material`, `SocketHueso`, `EmisorParticulas`, `Materiales`, `SpriteRenderer`, `Animador2D`, `Model`, `Tilemap`, `Terreno`, `AnimadorTransform` и `AnimadorEsqueletico`. |
| `void registrarInterfaz()` | Регистрирует свойства `AudioSource`, `Musica`, `InterfaceComponent`, `Canvas` и `Script`. |
| `void registrarEfectos()` | Регистрирует скалярные свойства `EfectoPantalla`, такие как shader проекта и режим фиксации. |

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `DefPropiedad conMinimo(DefPropiedad propiedad,float minimo)` | Возвращает свойство с допустимым минимумом; меньшие значения отклоняются при проверке и записи. |
| `DefPropiedad conRango(DefPropiedad propiedad,float minimo,float maximo)` | Возвращает свойство с допустимым диапазоном `[minimo, maximo]`; значения вне его или неконечные отклоняются при проверке и записи. |
| `DefPropiedad conDefecto(DefPropiedad propiedad,std::string texto)` | Возвращает свойство с `porDefecto`, равным `texto`. |

## [`Inspeccion/PropiedadesComponentes.cpp`](../../FunshiEngineGL/src/Inspeccion/PropiedadesComponentes.cpp)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `DefPropiedad aplicarRango(DefPropiedad p)` | Оборачивает `validar` и `escribir` свойства проверкой диапазона: текст должен быть конечным float в пределах заданных минимума и максимума; в противном случае операция завершается ошибкой с причиной в `error`. |

## [`Inspeccion/PropiedadesComponentesDetalle.h`](../../FunshiEngineGL/src/Inspeccion/PropiedadesComponentesDetalle.h)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `template<typename T> DefPropiedad propiedadFlotante(std::string nombre,std::string etiqueta,std::function<float (T *)> getter,std::function<void (T *,float)> setter)` | Создаёт свойство с плавающей точкой для компонента `T` на основе геттера и сеттера: читает через `textoFlotante`, проверяет и записывает через `leerFlotante`. |
| `template<typename T> DefPropiedad propiedadFlotanteValidado(std::string nombre,std::string etiqueta,std::function<float (T *)> getter,std::function<bool (T *,float)> setter)` | Создаёт свойство с плавающей точкой, сеттер которого возвращает `bool`; если компонент отвергает значение, `escribir` завершается ошибкой с сообщением "el motor rechazo el valor". |
| `template<typename T> DefPropiedad propiedadBooleana(std::string nombre,std::string etiqueta,std::function<bool (T *)> getter,std::function<void (T *,bool)> setter)` | Создаёт логическое свойство для компонента `T`, которое читается и записывается как `true`/`false` (также принимает `1`/`0`). |
| `template<typename T> DefPropiedad propiedadEntera(std::string nombre,std::string etiqueta,std::function<int (T *)> getter,std::function<void (T *,int)> setter)` | Создаёт целочисленное свойство для компонента `T`, которое читается через `textoEntero`, а проверяется и записывается через `leerEntero`. |
| `template<typename T> DefPropiedad propiedadTexto(std::string nombre,std::string etiqueta,std::function<std::string (T *)> getter,std::function<void (T *,const std::string &)> setter)` | Создаёт текстовое свойство для компонента `T`; любой текст допустим и передаётся сеттеру как есть. |
| `template<typename T> DefPropiedad propiedadEnumeracion(std::string nombre,std::string etiqueta,std::vector<std::string> admitidos,std::function<int (T *)> getter,std::function<void (T *,int)> setter)` | Создаёт свойство-перечисление, которое читается и записывается по имени значения в `admitidos`; если прочитанное целое вне диапазона, показывается его номер, а недопустимые тексты отклоняются со списком допустимых значений. |
| `template<typename T> DefPropiedad propiedadVec2(std::string nombre,std::string etiqueta,std::function<std::array<float,2> (T *)> getter,std::function<void (T *,float,float)> setter)` | Создаёт свойство `Vec2` для компонента `T`, которое читается как два числа, разделённых пробелом, и записывается через `leerVec2`. |
| `template<typename T> DefPropiedad propiedadVec3(std::string nombre,std::string etiqueta,std::function<std::array<float,3> (T *)> getter,std::function<void (T *,float,float,float)> setter)` | Создаёт свойство `Vec3` для компонента `T`, которое читается как три числа, разделённых пробелом, и записывается через `leerVec3`. |
| `template<typename T> DefPropiedad propiedadVec4(std::string nombre,std::string etiqueta,std::function<std::array<float,4> (T *)> getter,std::function<void (T *,float,float,float,float)> setter)` | Создаёт свойство `Vec4` для компонента `T`, которое читается как четыре числа, разделённых пробелом, и записывается через `leerVec4`. |
| `std::vector<DefPropiedad> propiedadesCapasTerreno()` | Возвращает свойства слоёв `Terreno`: `layerCount`, `blendContrast` и `layers`, последнее — с полным списком слоёв в JSON, при записи которого корректируются количество и данные каждого слоя. |

## [`Inspeccion/PropiedadesComponentesFisica.cpp`](../../FunshiEngineGL/src/Inspeccion/PropiedadesComponentesFisica.cpp)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `template<typename T> void agregarVisualesCollider(std::vector<DefPropiedad> & props)` | Добавляет в `props` общие визуальные свойства коллайдера `T`: локальное смещение, видимость в сцене, признак использования пользовательского цвета и цвет RGBA. |

## [`Inspeccion/PropiedadesTerreno.cpp`](../../FunshiEngineGL/src/Inspeccion/PropiedadesTerreno.cpp)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `json capasAJson(const Terreno & t)` | Преобразует слои раскраски ландшафта в JSON-массив с именем, цветом, текстурой, размером текстуры, картой нормалей, силой нормалей и анти-тайлингом каждого слоя. |
| `bool capasDesdeJson(const std::string & texto,const Terreno & t,std::vector<CapaTerreno> & capas,std::string & error)` | Разбирает JSON-массив из 1–`Terreno::kCapasMax` слоёв; каждое опущенное поле получает значение существующего слоя в этой позиции или нового слоя. Возвращает `false` с причиной в `error`, если JSON не является допустимым списком, слой не является объектом или цвет не содержит трёх чисел. |

## [`Inspeccion/TextoValor.h`](../../FunshiEngineGL/src/Inspeccion/TextoValor.h)

### `enum MotorInspeccion::TipoValor`

Типы данных, которые API инспекции читает и записывает в виде текста: `Entero`, `Flotante`, `Booleano`, `Texto`, `Vec2`, `Vec3`, `Vec4` и `Enumeracion`.

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `const char * nombreDeTipoValor(TipoValor tipo)` | Возвращает понятное имя `TipoValor` или `"Desconocido"`, если оно не распознано. |
| `std::string textoEntero(int valor)` | Возвращает целое число в виде десятичного текста. |
| `std::string textoFlotante(float valor)` | Возвращает кратчайшее представление (от 6 до 9 значащих цифр), которое при обратном чтении даёт тот же `float`; неконечные значения записываются как `nan`, `inf` или `-inf`. |
| `std::string textoBooleano(bool valor)` | Возвращает `"true"` или `"false"`. |
| `std::string textoVec2(float x,float y)` | Возвращает два значения с плавающей точкой, разделённые пробелом. |
| `std::string textoVec3(float x,float y,float z)` | Возвращает три значения с плавающей точкой, разделённые пробелами. |
| `std::string textoVec4(float x,float y,float z,float w)` | Возвращает четыре значения с плавающей точкой, разделённые пробелами. |
| `bool leerEntero(const std::string & texto,int & valor,std::string & error)` | Разбирает обрезанный текст как десятичное целое. Возвращает `false` с причиной в `error`, не изменяя `valor`, если текст пуст, содержит лишние символы или выходит за диапазон `int`. |
| `bool leerFlotante(const std::string & texto,float & valor,std::string & error)` | Разбирает обрезанный текст как число с плавающей точкой. Возвращает `false` с причиной в `error`, не изменяя `valor`, если текст пуст, не является числом или не конечен. |
| `bool leerBooleano(const std::string & texto,bool & valor,std::string & error)` | Разбирает `true`/`1` или `false`/`0` без учёта регистра. Для любого другого текста возвращает `false` с причиной в `error`. |
| `bool leerVec2(const std::string & texto,float & x,float & y,std::string & error)` | Разбирает ровно два числа с плавающей точкой, разделённых пробелами, запятыми или точками с запятой. Возвращает `false` с причиной, если количество или какое-либо число недопустимо. |
| `bool leerVec3(const std::string & texto,float & x,float & y,float & z,std::string & error)` | Разбирает ровно три числа с плавающей точкой, разделённых пробелами, запятыми или точками с запятой. Возвращает `false` с причиной, если количество или какое-либо число недопустимо. |
| `bool leerVec4(const std::string & texto,float & x,float & y,float & z,float & w,std::string & error)` | Разбирает ровно четыре числа с плавающей точкой, разделённых пробелами, запятыми или точками с запятой. Возвращает `false` с причиной, если количество или какое-либо число недопустимо. |

## [`Inspeccion/TextoValor.cpp`](../../FunshiEngineGL/src/Inspeccion/TextoValor.cpp)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `std::string recortar(const std::string & texto)` | Возвращает `texto` без начальных и конечных пробельных символов. |
| `std::vector<std::string> separarNumeros(const std::string & texto)` | Разбивает `texto` на части, разделённые пробелами, запятыми или точками с запятой, отбрасывая повторяющиеся разделители. |
