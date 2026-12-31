# Справочник API — Runtime

[Español](Runtime.md) · [English](Runtime.en.md) · [Português](Runtime.pt.md) · **Русский** · [Deutsch](Runtime.de.md) · [日本語](Runtime.ja.md)

Точки входа и ядро выполнения экспортированной игры без кода редактора. Содержит `NucleoRuntimeJuego` (загрузка сцены, действия ввода, цикл обновления и рендеринга, пауза и сенсорный ввод), настольный `main` с GLFW и ImGui и запуск на Android с GameActivity и EGL, включая извлечение ассетов APK на диск.

Каждый файл `FunshiEngineGL/src/` приводится со своими классами, структурами, объединениями и перечислениями; под каждым типом — таблица со всеми его функциями-членами. Функции, не принадлежащие типу (свободные, уровня пространства имён или внутренние для файла), перечислены в конце каждого файла.

## [`Runtime/Android/GestorAssetsAndroid.h`](../../FunshiEngineGL/src/Runtime/Android/GestorAssetsAndroid.h)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `bool sincronizarAssetsADisco(AAssetManager * manager,const std::string & internalDataPath,const std::string & versionBuild,std::string & directorioDatosOut)` | Извлекает `assets/Data/` из APK в `internalDataPath/Data/`, когда ключ версии (версия сборки плюс `funshi_build_id.txt`) отличается от сохранённого в `.funshi_version`; копирует по манифесту или, если его нет, по фиксированному списку папок и записывает новый ключ. Возвращает каталог данных в `directorioDatosOut` и `false`, если отсутствует менеджер или путь. |

## [`Runtime/Android/GestorAssetsAndroid.cpp`](../../FunshiEngineGL/src/Runtime/Android/GestorAssetsAndroid.cpp)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `bool copiarArchivoAsset(AAssetManager * manager,const std::string & rutaAsset,const fs::path & destino)` | Копирует ассет из APK в файл `destino` блоками по 64 КиБ, создавая родительские папки и усекая файл. Возвращает `false`, если ассет не существует или файл не удаётся открыть или записать. |
| `void copiarDirectorioAsset(AAssetManager * manager,const std::string & dirAsset,const fs::path & dirDestino)` | Копирует в `dirDestino` все файлы, перечисленные `AAssetManager` в указанном каталоге ассетов, не спускаясь в подкаталоги. |
| `bool copiarDesdeManifiesto(AAssetManager * manager,const fs::path & destino,int & copiadosOut)` | Читает `Data/funshi_manifest.txt` из APK и копирует каждый указанный путь (относительно `Data/`) в `destino`, пропуская абсолютные пути или пути с `..`; помещает в `copiadosOut` количество скопированных файлов. Возвращает `false`, если манифеста нет. |

## [`Runtime/Android/MainAndroid.cpp`](../../FunshiEngineGL/src/Runtime/Android/MainAndroid.cpp)

### `struct (анонимное)::EstadoAndroid`

Состояние Android-приложения: display, поверхность и контекст EGL, размер поверхности, флаги активности и ImGui, основной сенсорный указатель ImGui, `NucleoRuntimeJuego` и распакованный каталог данных.

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `bool iniciarEgl(EstadoAndroid & st,ANativeWindow * ventana)` | Инициализирует EGL поверх нативного окна с конфигурацией RGBA8 и 24-битной глубиной, создаёт поверхность и контекст OpenGL ES 3, делает его текущим и считывает размер поверхности. Возвращает `false`, если какой-либо шаг не удался. |
| `void iniciarImGuiAndroid(EstadoAndroid & st)` | Создаёт контекст ImGui без ini-файлов и журнала, с размером поверхности и тёмным стилем, и инициализирует бэкенд OpenGL3 с `#version 300 es`. Ничего не делает, если он уже активен. |
| `void apagarImGuiAndroid(EstadoAndroid & st)` | Завершает OpenGL3-бэкенд ImGui и уничтожает его контекст, если он был активен. |
| `void apagarEgl(EstadoAndroid & st)` | Завершает ImGui, освобождает текущий контекст, уничтожает контекст и поверхность EGL, завершает display и сбрасывает handle в нулевые значения. |
| `void actualizarMargenesSeguros(android_app * app,EstadoAndroid & st)` | Читает отступы выреза экрана и системных панелей из `GameActivity` и передаёт ядру безопасные отступы UI, используя наибольший горизонтальный отступ с обеих сторон. |
| `void manejarComando(android_app * app,int32_t cmd)` | Обрабатывает команды жизненного цикла приложения: при создании окна инициализирует EGL, бэкенд рендеринга, ImGui и ядро; при его уничтожении выключает EGL; при паузе и возобновлении вызывает `pausar` и `reanudar` ядра. |
| `void procesarEntradaTactil(android_app * app,EstadoAndroid & st)` | Вычитывает события движения `GameActivity`, переводит каждый указатель в `AccionToque` и внедряет его в ядро; первый нажатый указатель дополнительно питает мышь ImGui, пока не будет отпущен или отменён. |
| `JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM * vm,void *)` | Точка загрузки JNI библиотеки: с `FUNSHI_JAVA` передаёт JVM приложения в `BackendJava`. Возвращает `JNI_VERSION_1_6`. |
| `void android_main(android_app * app)` | Точка входа Android-приложения: устанавливает `FUNSHI_SAVE_DIR`, синхронизирует ассеты на диск и выполняет цикл обработки событий looper, сенсорного ввода, безопасных отступов, кадра ядра с ImGui и обмена buffer EGL до запроса уничтожения приложения; при выходе завершает ядро и EGL. |

## [`Runtime/NucleoRuntimeJuego.h`](../../FunshiEngineGL/src/Runtime/NucleoRuntimeJuego.h)

### `class NucleoRuntimeJuego`

Платформонезависимое ядро выполнения экспортированной игры. Владеет `GameScene`, загружает её из каталога данных с действиями ввода и настройками производительности, продвигает и отрисовывает каждый кадр, управляет паузой мобильного жизненного цикла и внедряет клавиатурный ввод и касания в сцену; используется запуском на Android.

| Функция | Описание |
|---|---|
| `NucleoRuntimeJuego()` | Конструктор по умолчанию: оставляет ядро без сцены, незапущенным и без паузы. |
| `~NucleoRuntimeJuego()` | Деструктор: вызывает `apagar()`, чтобы остановить симуляцию, выгрузить скрипты и освободить сцену. |
| `bool iniciar(const std::string & directorioDatos)` | Отключает горячую перезагрузку скриптов, создаёт `GameScene`, читает `JuegoExportado.json`, задаёт корень ассетов и размерность, загружает начальную сцену из экспортированного каталога, действия ввода и их профиль и конфигурацию производительности и оставляет сцену запущенной в игровом режиме. Возвращает `true` (в том числе если она уже была запущена). |
| `void pasoFrame(float deltaTime,int ancho,int alto)` | Продвигает симуляцию сцены на `deltaTime`, очищает framebuffer цветом фона сцены и отрисовывает её. Ничего не делает, если ядро не запущено, на паузе или размер не положителен. |
| `void pausar()` | Ставит симуляцию сцены на паузу и устанавливает в 0 общую громкость и громкость музыки аудио. Ничего не делает, если ядро не запущено или уже на паузе. |
| `void reanudar()` | Возобновляет симуляцию сцены и восстанавливает общую громкость и громкость музыки до 1. Ничего не делает, если ядро не запущено или не на паузе. |
| `bool pausado() const` | Сообщает, находится ли ядро на паузе. |
| `void fijarMargenesSegurosUI(float izquierda,float derecha,float arriba,float abajo)` | Передаёт сцене безопасные отступы экрана в пикселях для графического интерфейса. |
| `void inyectarTecla(int codigoGlfw,int accion)` | Регистрирует в сцене событие клавиатуры с кодом и действием GLFW для скриптов. |
| `void inyectarToque(int pointerId,AccionToque accion,float x,float y)` | Внедряет сенсорное событие: указатель 0 дополнительно перемещает мышь и нажимает или отпускает левую кнопку для скриптов; все указатели доступны как виртуальный ввод `TOUCH_POINTER_<id>` (1 при нажатии или перемещении, 0 при отпускании) и как событие `onToque`. |
| `void inyectarTactilVirtual(const std::string & id,float valor)` | Задаёт значение виртуального сенсорного элемента управления с идентификатором `id` во вводе скриптов сцены. |
| `void apagar()` | Очищает состояние симуляции, выгружает скрипты и освобождает сцену, затем завершает среду выполнения скриптов. Ничего не делает, если ядро не было запущено. |
| `bool cierreSolicitado() const` | Указывает, запросил ли скрипт закрытие игры. |
| `GameScene * escena()` | Возвращает сцену игры или `nullptr`, если игра не запущена. |
| `const GameScene * escena() const` | Возвращает сцену игры как константный указатель или `nullptr`, если игра не запущена. |

### `enum NucleoRuntimeJuego::AccionToque`

Тип события сенсорного указателя: `Presionar`, `Mover`, `Soltar` или `Cancelar`.

## [`Runtime/main_juego.cpp`](../../FunshiEngineGL/src/Runtime/main_juego.cpp)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `static std::string redirigirSalidaALog(char * argv0)` | Перенаправляет `stdout` и `stderr` экспортированной игры в файл `JuegoExportado_<fecha UTC>.log` в первой доступной для записи папке из `RutasLog::candidatas` и возвращает путь к выбранному файлу. |
| `static int EjecutarJuego(int argc,char * argv[])` | Запускает экспортированную настольную игру: перенаправляет вывод в журнал, читает `JuegoExportado.json`, создаёт окно GLFW с OpenGL 3.3 и ImGui, применяет значок, загружает начальную сцену, действия ввода и настройки производительности, переходит в состояние `Playing` и выполняет цикл обновления и рендеринга до закрытия окна; при закрытии освобождает все ресурсы. Возвращает 0 или -1, если окно не удалось создать. |
| `int WINAPI WinMain(HINSTANCE,HINSTANCE,LPSTR,int)` | Точка входа Windows без консоли: преобразует командную строку UTF-16 в аргументы в активной кодовой странице, вызывает `EjecutarJuego` и освобождает копии. Возвращает код `EjecutarJuego`. |
| `int main(int argc,char * argv[])` | Точка входа вне Windows: делегирует `EjecutarJuego` и возвращает его результат. |
