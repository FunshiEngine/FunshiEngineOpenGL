# Справочник API — GestorDeArchivos

[Español](GestorDeArchivos.md) · [English](GestorDeArchivos.en.md) · [Português](GestorDeArchivos.pt.md) · **Русский** · [Deutsch](GestorDeArchivos.de.md) · [日本語](GestorDeArchivos.ja.md)

Доступ к файловой системе для обозревателя редактора: строит с помощью `std::filesystem` связное дерево папок и файлов проекта и предоставляет операции создания, удаления, копирования, переименования и перемещения. Включает иерархию `File`/`Carpeta`, образующую узлы дерева, и `Binario` — обёртку для открытия двоичных файлов на чтение или запись.

Каждый файл `FunshiEngineGL/src/` приводится со своими классами, структурами, объединениями и перечислениями; под каждым типом — таблица со всеми его функциями-членами. Функции, не принадлежащие типу (свободные, уровня пространства имён или внутренние для файла), перечислены в конце каждого файла.

## [`GestorDeArchivos/Binario.h`](../../FunshiEngineGL/src/GestorDeArchivos/Binario.h)

### `class Binario`

Обёртка двоичного файла, идентифицируемого по пути, которая владеет `std::ofstream` и `std::ifstream`, создаваемыми по требованию для записи или чтения. Не копируется. Также может писать во внешний уже открытый `std::ostream`/`std::istream` (например, в памяти), которым не владеет, или читать из него — с теми же байтами, что и в файле.

| Функция | Описание |
|---|---|
| `explicit Binario(std::string path)` | Сохраняет путь к файлу, не открывая никакого потока. |
| `explicit Binario(std::ostream & salida)` | Использует `salida` как поток записи, не владея им, без пути (`getPath()` возвращает пустую строку). Поток должен существовать до `ofCloseBinary()`. |
| `explicit Binario(std::istream & entrada)` | Использует `entrada` как поток чтения, не владея им, без пути (`getPath()` возвращает пустую строку). Поток должен существовать до `ifCloseBinary()`. |
| `~Binario()` | Закрывает и освобождает созданные потоки записи и чтения. |
| `Binario(const Binario &) = delete` | Копирующий конструктор удалён: `Binario` не копируется. |
| `Binario & operator =(const Binario &) = delete` | Удалённый оператор копирующего присваивания: `Binario` нельзя копировать. |
| `std::string getPath()` | Возвращает путь к файлу. |
| `bool ofOpenBinary()` | Отбрасывает прежний поток записи и открывает новый в двоичном режиме, усекая файл. Возвращает `false` и сообщает об этом через `std::cerr`, если файл не удаётся открыть; в этом случае существующий файл остаётся нетронутым. С внешним потоком ничего не открывает и возвращает, находится ли поток в исправном состоянии. |
| `bool ifOpenBinary()` | Отбрасывает прежний поток чтения и открывает новый в двоичном режиме. Возвращает `false` и сообщает об этом через `std::cerr`, если файл не удаётся открыть. С внешним потоком ничего не открывает и возвращает, находится ли поток в исправном состоянии. |
| `void ofCloseBinary()` | Закрывает поток записи, если он есть, не освобождая его. Внешний поток сбрасывает через `flush()` и отпускает, не закрывая. |
| `void ifCloseBinary()` | Закрывает поток чтения, если он есть, не освобождая его. Внешний поток отпускает, не закрывая. |
| `std::ofstream * getOfBinariFile()` | Возвращает файловый поток записи (принадлежит `Binario`) или `nullptr`, если он ни разу не открывался или используется внешний поток. |
| `std::ifstream * getIfBinariFile()` | Возвращает файловый поток чтения (принадлежит `Binario`) или `nullptr`, если он ни разу не открывался или используется внешний поток. |
| `std::ostream * getSalida()` | Возвращает текущий поток записи: внешний или файловый (даже если файл не удалось открыть); `nullptr`, если потока нет. |
| `std::istream * getEntrada()` | Возвращает текущий поток чтения: внешний или файловый (даже если файл не удалось открыть); `nullptr`, если потока нет. |
| `bool salidaAbierta() const` | Показывает, есть ли пригодный поток записи: внешний или открытый файл. |
| `bool entradaAbierta() const` | Показывает, есть ли пригодный поток чтения: внешний или открытый файл. |

## [`GestorDeArchivos/Carpeta.h`](../../FunshiEngineGL/src/GestorDeArchivos/Carpeta.h)

### `class Carpeta`

Узел папки дерева файлов, производный от `File`, с индикатором того, открыт ли он (развёрнут) в обозревателе.

| Функция | Описание |
|---|---|
| `explicit Carpeta(std::string pathName)` | Создаёт папку с её именем и оставляет её закрытой. |
| `bool isOpen()` | Возвращает `true`, если папка помечена как открытая. |
| `void setStateOpenOrClose(bool open)` | Помечает папку как открытую или закрытую. |

## [`GestorDeArchivos/File.h`](../../FunshiEngineGL/src/GestorDeArchivos/File.h)

### `class File`

Базовый узел дерева файлов: хранит имя элемента и путь к содержащей его папке. `Carpeta` специализирует его для каталогов.

| Функция | Описание |
|---|---|
| `explicit File(std::string pathName)` | Создаёт узел с его именем и пустым путём к содержащей папке. |
| `virtual ~File() = default` | Виртуальный деструктор по умолчанию. |
| `virtual std::string getPathRoot()` | Возвращает путь к папке, содержащей элемент. |
| `virtual std::string getPathName()` | Возвращает имя элемента. |
| `virtual void setPathRoot(std::string pathRoot)` | Назначает путь к папке, содержащей элемент. |

## [`GestorDeArchivos/GestorDeArchivos.h`](../../FunshiEngineGL/src/GestorDeArchivos/GestorDeArchivos.h)

### `class GestorDeArchivos`

Менеджер файловой системы обозревателя: строит `ArbolEnlazado<File*>` с папками и файлами проекта (не следуя по символическим ссылкам) и выполняет дисковые операции через `std::filesystem`. Владеет построенным деревом и освобождает `File*` его узлов; не копируется.

| Функция | Описание |
|---|---|
| `void recorrerDir(const std::string & path,Position<File * > * parent)` | Рекурсивно обходит каталог `path` и добавляет потомками `parent` по `Carpeta` или `File` на каждую запись с её содержащим путём. Пропускает символические ссылки и ошибочные записи и ничего не делает, если каталог не удаётся открыть. |
| `void liberarPreOrden(ArbolEnlazado<File * > * arbol,Position<File * > * p)` | Освобождает в прямом порядке `File*` поддерева, начинающегося в `p`, не уничтожая узлы дерева. |
| `bool compareTreesByPath(ArbolEnlazado<File * > * first,ArbolEnlazado<File * > * second)` | Возвращает `true`, если два дерева имеют одинаковую структуру с одинаковыми именами и путями в каждом узле; два пустых дерева равны. |
| `bool preOrdenNoExaustivo(ArbolEnlazado<File * > * first,ArbolEnlazado<File * > * second,Position<File * > * left,Position<File * > * right)` | Рекурсивно сравнивает в прямом порядке поддеревья `left` и `right` (имя, путь, количество и порядок потомков) и возвращает `false` при первом различии. |
| `explicit GestorDeArchivos(std::string pathProyect,std::string rootName="FunshiEngine-DATA")` | Создаёт пустое дерево и строит его из `pathProyect` с помощью `setTreeFilePath`, используя `rootName` (по умолчанию "FunshiEngine-DATA") в качестве имени корня. |
| `~GestorDeArchivos()` | Освобождает `File*` всех узлов и дерево. |
| `GestorDeArchivos(const GestorDeArchivos &) = delete` | Копирующий конструктор удалён: `GestorDeArchivos` не копируется. |
| `GestorDeArchivos & operator =(const GestorDeArchivos &) = delete` | Удалённый оператор копирующего присваивания: `GestorDeArchivos` нельзя копировать. |
| `ArbolEnlazado<File * > * getTreeFilePath()` | Возвращает текущее дерево файлов (принадлежит менеджеру). |
| `bool setTreeFilePath(const std::string & path,std::string name)` | Перестраивает дерево от `path` с корнем `Carpeta` с именем `name` (или текущим именем, если оно пусто). Если результат отличается от предыдущего дерева, заменяет его, освобождает старое и возвращает `true`; если он идентичен, отбрасывает новое и возвращает `false`. |
| `const std::string & getRootName() const` | Возвращает имя корневой папки дерева. |
| `bool eliminarCarpeta(const std::string & path)` | Рекурсивно удаляет папку или файл `path`. Возвращает `true`, если ошибки не было и был удалён хотя бы один элемент. |
| `bool eliminarArchivo(const std::string & path)` | Удаляет обычный файл `path`. Возвращает `false`, если путь пуст, не является обычным файлом или удаление не удаётся. |
| `bool crearCarpeta(const std::string & path)` | Создаёт каталог `path`. Возвращает `false`, если путь пуст, каталог уже существовал или система отклоняет создание. |
| `bool crearArchivo(const std::string & path,const std::string & contenido)` | Создаёт или усекает файл `path` в двоичном режиме и записывает `contenido`. Возвращает `false`, если путь пуст или открытие или запись не удались. |
| `bool copiarCarpeta(const std::string & origen,const std::string & destino)` | Рекурсивно копирует `origen` в `destino`, перезаписывая существующие файлы. Возвращает `false`, если какой-либо путь пуст, если место назначения находится внутри источника или если копирование не удалось или не оставило каталог в `destino`. |
| `bool copiarArchivo(const std::string & origen,const std::string & destino)` | Копирует файл `origen` в `destino`, перезаписывая его, если он существует. Возвращает `false`, если какой-либо путь пуст или копирование не удалось. |
| `bool renombrar(const std::string & ruta,const std::string & nuevoNombre)` | Переименовывает элемент `ruta` в `nuevoNombre` внутри той же папки. Возвращает `false`, если какой-либо аргумент пуст, имя содержит `/` или `\`, цель существует и является другим элементом или переименование не удалось. |
| `bool mover(const std::string & origen,const std::string & destino)` | Перемещает файл или папку по полному пути `destino` через `rename`, а при неудаче (например, между томами) копирует и удаляет источник. Возвращает `false`, если источник не существует, место назначения уже существует, папка переместилась бы внутрь самой себя или операция не удалась. |

## [`GestorDeArchivos/GestorDeArchivos.cpp`](../../FunshiEngineGL/src/GestorDeArchivos/GestorDeArchivos.cpp)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `bool destinoDentroDelOrigen(const std::filesystem::path & origen,const std::filesystem::path & destino)` | Возвращает `true`, если путь назначения, лексически нормализованный, находится внутри исходного пути или совпадает с ним (покомпонентное сравнение с помощью `rutaBajo`). |
