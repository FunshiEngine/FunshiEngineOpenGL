# Камеры и предпросмотр в реальном времени (Этап 2)

[Español](CAMARAS_VISTAS_PREVIAS.md) · [English](CAMARAS_VISTAS_PREVIAS.en.md) · [Português](CAMARAS_VISTAS_PREVIAS.pt.md) · **Русский** · [Deutsch](CAMARAS_VISTAS_PREVIAS.de.md) · [日本語](CAMARAS_VISTAS_PREVIAS.ja.md)

Документация этапа 2: камера из глобального объекта (`Camera`) превратилась в
**компонент** (`CameraComponent`), привязанный к `GameObject`, с
**предпросмотром в реальном времени**: каждая камера с включённым флажком
*Предпросмотр* рендерит сцену в текстуру (FBO) и показывает её в собственном
окне ImGui («Предпросмотр: \<имя\>»).

Здесь описаны порядок редактирования (окно «Камеры»), исправление найденных
падений и диагностика ошибки с чёрным окном предпросмотра.

---

## 1. Итог того, что было сделано

| Часть | Что решает |
|---|---|
| `CameraComponent` | Камера как компонент, прикрепляемый к любому `GameObject`; вид выводится из глобального `Transform` владельца. Собственная FPS-навигация, матрицы вида/проекции, флаг `pintar` для предпросмотра. |
| `RenderTarget` | Рендер в текстуру через FBO (framebuffer + цветовая текстура + renderbuffer глубины) без GLAD/glew: функции загружаются по указателю через `glfwGetProcAddress`. |
| Окно «Камеры» | Создание камер из активного вида, выбор камеры для навигации, включение/выключение её предпросмотра и удаление. |
| Предпросмотры | Пассивное окно ImGui для каждой камеры, показывающее в реальном времени то, что она видит. |
| Исправления падений | Порча сериализации с `CameraComponent` и stack-buffer-overflow в маркере пирамиды видимости (≥2 камер). |
| Исправление рендера | Чёрное окно предпросмотра из-за состояния целевого буфера FBO (`glDrawBuffer`). |

---

## 2. `CameraComponent` — камера как компонент

Файл: `src/Objetos/Componentes/CameraComponent.h` (+ `.cpp`).

Тот же шаблон, что и у `Light`: компонент прикрепляется к `GameObject`, обычно к
пустому объекту с `Transform`. Положение/ориентация вида выводятся из
**глобального** `Transform` владельца, поэтому гизмо и инспектор могут
редактировать камеру как любой другой объект.

Внутреннее состояние:

- `m_pos[3]`, `m_dir[3]`, `m_left[3]`, `m_up[3]` — базис вида.
- `yawX` / `yawY` — накопители поворота мышью (FPS-навигация).
- `speed` (5.0), `fov` (45°), `nearPlane` (0.1), `farPlane` (1000).
  - Примечание: основной проход раньше использовал `gluPerspective(far=500)`;
    теперь всегда используется `farPlane = 1000`.
- `pintar` (bool, по умолчанию `false`) — флаг предпросмотра. Сериализуется
  вместе с остальным компонентом.

Важный API:

- `setUp(GameObject*)` — привязывает камеру к владельцу.
- `getViewMatrix(float*)` / `getProjectionMatrix(float*, float aspect)` —
  некэшируемые матрицы; вид пересчитывается из текущего `Transform` (гизмо,
  выбор объектов и рендер используют один источник истины).
- `forward/back/left/right/up/down/diagonales(float dt)` и
  `updateYaw(dx, dy)` — FPS-навигация (тот же API, что у старой `Camera`).
- `getPintar()/setPintar(bool)` — управление предпросмотром.

---

## 3. `RenderTarget` — рендер в текстуру (FBO)

Новый файл: `src/Rendering/RenderTarget.h` (+ `.cpp`).

Цель: рисовать сцену с любой камеры в текстуру, не завися от GLAD/glew. FBO —
расширение, которое системный `gl.h` объявляет не на всех платформах; функции
загружаются по указателю тем же механизмом, что использует GLFW:

```cpp
typedef void (GLAPIENTRY* FN_BindFramebuffer)(GLenum, GLuint);
// ... 10 punteros: Gen/Delete/Bind Framebuffer y Renderbuffer,
//     FramebufferTexture2D, FramebufferRenderbuffer, RenderbufferStorage,
//     CheckFramebufferStatus ...
template <typename T>
void cargar(const char* nombre, T& destino) {
    if (!destino) destino = reinterpret_cast<T>(glfwGetProcAddress(nombre));
}
bool funcionesCargadas() {
    cargar("glGenFramebuffers", pfnGenFramebuffers);
    cargar("glBindFramebuffer", pfnBindFramebuffer);
    // ...
    return /* todos no nulos */;
}
```

Жизненный цикл / операции:

- `resize(w, h)` — создаёт FBO + текстуру RGBA8 (фильтр `GL_LINEAR`,
  `GL_CLAMP_TO_EDGE`) + renderbuffer глубины `GL_DEPTH_COMPONENT24`,
  присоединяет цвет к `GL_COLOR_ATTACHMENT0` и глубину, проверяет
  `glCheckFramebufferStatus`. Ничего не делает, если размер не изменился (так
  текстура повторно используется между кадрами).
- `bind()` — `glBindFramebuffer(GL_FRAMEBUFFER, fbo)` **и вдобавок
  принудительно задаёт буфер записи/чтения FBO** (см. §6.3, это исправление
  чёрного окна):

```cpp
void RenderTarget::bind() {
    if (!fbo || !pfnBindFramebuffer) return;
    pfnBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glDrawBuffer(GL_COLOR_ATTACHMENT0);
    glReadBuffer(GL_COLOR_ATTACHMENT0);
}
```

- `unbind()` — возвращает framebuffer 0 (окно).
- FBO **повторно используются для каждого объекта между кадрами**: они не
  пересоздаются, пока не изменится размер. Это избавляет GPU от постоянного
  пересоздания текстур.
- Если `funcionesCargadas()` не срабатывает (GPU без FBO), выводится
  `[RenderTarget] FBO no disponible en este GPU.`, и предпросмотры просто не
  рисуются.

---

## 4. Конвейер предпросмотра в `GameScene`

### 4.1 `dibujarViewportsPrevios()` — проход в FBO

Выполняется **до** основного прохода, на каждом кадре:

1. Перебирает `GameObject` с `CameraComponent` и `getPintar() == true`.
2. `camara->setUp(objeto)` (привязка к владельцу).
3. Берёт или создаёт повторно используемый `RenderTarget` этого объекта.
4. `resize(400, 250)` → `bind()` → `glViewport(0,0,400,250)` →
   `glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT)` (аналог исправления с
   чистым буфером; убирает мусор в первом кадре).
5. Вычисляет view/projection этой камеры с `aspect = 400/250`.
6. `dibujarEscena(view, projection, objeto)` — дополнительный параметр — это
   **«глаз»**: камера, которая смотрит. Маркер её пирамиды видимости не
   рисуется (камера не рисует саму себя).
7. `RenderTarget::unbind()`.

```cpp
camara->setUp(objeto);
// reutilizar el FBO del frame anterior del mismo objeto...
target->resize(kPreviewW, kPreviewH);
target->bind();
glViewport(0, 0, kPreviewW, kPreviewH);
glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

float view[16], projection[16];
camara->getViewMatrix(view);
camara->getProjectionMatrix(projection,
                            kPreviewW / (float)kPreviewH);
dibujarEscena(view, projection, objeto);
RenderTarget::unbind();
```

Константы: `kPreviewW = 400`, `kPreviewH = 250` (`GameScene.h`).

### 4.2 Переработка отрисовки с «глазом»

`dibujarEscena(view, projection, camaraOjo)` → `dibujarGameObjectsConOjo(...)`
→ `dibujarObjectConOjo(...)`. Раньше отрисовка шла напрямую из `Camera`.
Теперь рендер использует матрицы активной камеры, а маркеры пирамид видимости
рисуются только для камер, которые **не** являются глазом.

Основной проход (`gameScene()`):

```cpp
dibujarViewportsPrevios();
RenderTarget::unbind();          // volver al framebuffer de la ventana
glViewport(0, 0, fbW, fbH);
// view/projection de getActiveCamera()
dibujarEscena(view, projection, activeCameraObject);
```

### 4.3 `pintarViewportsGUI()` — показ текстур

Внутри `GUI()` (только когда редактор активен, см. §7):

- Для каждого предпросмотра рисуется
  `ImGui::Begin("Предпросмотр: <inputName>")`.
- `ImGui::Image` размером 400×250 с **перевёрнутыми по вертикали UV**
  `(0,1) → (1,0)`: у текстуры FBO начало координат внизу слева.
- Приведение id текстуры к `ImTextureID` использует `(intptr_t)`, чтобы не
  обрезать 64-битные указатели.
- Фиксированный начальный размер через
  `ImGui::SetNextWindowSize(..., ImGuiCond_Once)` (плавающие/сворачиваемые
  окна с родным расширением докинга ImGui).

---

## 5. Окно «Камеры» — порядок редактирования

Внутри `GUI()`: `pintarVentanaCamaras()` (одно-единственное окно
`ventanaCamarasAbierta`, открытое по умолчанию).

### 5.1 `agregarCamaraEnVistaActiva()` — создание камеры

1. Гарантирует наличие активной камеры (`getActiveCamera()`); берёт её
   глобальный `Transform`.
2. Создаёт пустой `GameObject` (`Modelos3D(nullptr)`) через
   `editorController->createGameObject`.
3. Копирует **перемещение и поворот** глобального `Transform` активной камеры
   (новая камера появляется, глядя туда же).
4. Уникальное имя вида `"Camara N"` (`N` берётся из `contadorCamaras` с
   проверкой на совпадение) — это нужно, потому что ImGui различает окна по
   заголовку, а предпросмотры используют имя объекта.
5. `pintar = true` (её предпросмотр появляется сам), `setActiveCamera(creada)`
   и `selectObject(creada)`, чтобы её можно было расположить гизмо.

### 5.2 Элементы окна

- Кнопка **«Добавить камеру»** → создаёт камеру в активном виде (см. выше).
- Список объектов с камерой; в каждой строке:
  - `Selectable "Использовать"` → `setActiveCamera(objeto)` (навигация и
    основной вид переходят на эту камеру). Подсказка: *«Использовать эту камеру
    (навигация + вид)»*.
  - `Checkbox "Предпросмотр"` → `camara->setPintar(...)` (включает/выключает её
    окно предпросмотра).
  - `SmallButton "Удалить"` → удаляет камеру. Если это была
    `requestedActiveCamera`, она сбрасывается (чтобы `getActiveCamera`
    пересчитал). После изменения списка выполняется `break` (чтобы не
    продолжать перебор узлов, которых уже нет).

### 5.3 Определение активной камеры

`getActiveCamera()` (без бесконечной рекурсии; создание камеры по умолчанию
происходит только один раз):

1. Если `requestedActiveCamera` ещё существует в `sceneRegistry` и сохраняет
   свой `CameraComponent` → она и есть активная. Если её больше нет, значение
   сбрасывается в `nullptr`.
2. Иначе — **первая** камера сцены (линейный поиск).
3. Если в сцене нет ни одной → создаётся пустой объект `"CamaraPrincipal"` с
   `Transform` (положение `(0, 8, 40)`, взгляд по `-Z` к началу координат, где
   находится сетка; историческое положение `(1, 1, -50)` было к ней спиной) +
   `CameraComponent`, и попытка повторяется.

`setActiveCamera(object)` проверяет, что объект существует в `sceneRegistry` и
имеет `CameraComponent`; только тогда он присваивается `requestedActiveCamera`.

---

## 6. Ошибки, найденные и исправленные на этапе 2

### 6.1 Порча при сохранении/загрузке с камерами (сериализация)

**Симптом:** приложение закрывалось при добавлении камер и
сохранении/перезагрузке сцены.

**Причина:** сцена автоматически сохраняется при выходе и загружается при
запуске (`main.cpp`). `ComponentFactory` распознавал только тип `"Camera"`, а
RTTI-имя, которое оставляет сериализация, — `"CameraComponent"` (результат
`demangle(typeid(...).name())`). Не распознав имя, `loadComponent` пропускал
компонент, и двоичный поток **рассинхронизировался** → испорченные данные и
падение при загрузке сцен с камерами.

**Исправление** в `src/Objetos/Componentes/ComponentFactory.cpp`:

```cpp
if (typeName == "CameraComponent" || typeName == "Camera")
    return std::make_unique<CameraComponent>();
```

`"Camera"` сохраняется как псевдоним для обратной совместимости.

### 6.2 Stack-buffer-overflow в маркере пирамиды видимости

**Симптом:** падение (stack-buffer-overflow) при ≥2 камерах в сцене.

**Причина:** `dibujarMarcadorCamara` рисует октаэдр пирамиды видимости каждой
камеры по таблице `edges[12][2]` с индексами от 0 до 7, но вершины лежали в
двух отдельных массивах `vN[4][3]` / `vF[4][3]` по 4 элемента. Обращение к
`vN[7]` — чтение за пределами стека. Воспроизводилось с gdb + ASan (сборка с
санитайзерами, см. §8).

**Исправление:** один массив из 8 вершин:

```cpp
float vFrustum[8][3];   // se llena con los 4 del near + 4 del far
// edges[12][2] indexa 0..7 sobre vFrustum
```

### 6.3 Чёрное окно предпросмотра / «ничего не делает»

**Симптом (сообщение пользователя):** *«окно предпросмотра ничего не делает,
идея в том, чтобы камера была в этом окне»*: окно появлялось, но пустое/мёртвое.

**Диагностика (как нашли):** временно в проход предпросмотра встроили зонд
пикселей (чтение FBO через `glReadPixels` и подсчёт нечёрных пикселей).
Показательный результат:

| Сценарий | Нечёрных пикселей (из 100 000) |
|---|---|
| `dibujarEscena` в FBO без явного `glDrawBuffer` | **0** (пустая текстура) |
| С контрольным `glClear` (синим) перед отрисовкой | 23 180 (FBO **действительно** рисует) |
| С `glDrawBuffer(GL_COLOR_ATTACHMENT0)` + `glClear` | **92 330** |

FBO записывал правильно; проблема была в **состоянии целевого буфера**: в
устаревших GL-контекстах `DRAW_BUFFER` у FBO может остаться `GL_BACK`, и все
вызовы отрисовки отбрасываются, а текстура остаётся чёрной — ровно то окно,
«которое ничего не делает».

**Исправление** (двойное):

1. `RenderTarget::bind()` принудительно задаёт правильную цель FBO:
   ```cpp
   glDrawBuffer(GL_COLOR_ATTACHMENT0);
   glReadBuffer(GL_COLOR_ATTACHMENT0);
   ```
2. Проход предпросмотра делает явный `glClear(COLOR | DEPTH)` после `bind()` +
   `glViewport` (первый кадр без мусора).

**Мелкая находка (пока не исправлена):** `mallaScene` вызывает `glEndList()`
без предшествующего `glNewList` → возникает безобидная ошибка
`glGetError() == 0x0502` (GL_INVALID_OPERATION), которую терпит фиксированный
конвейер. Также остаётся **безобидное** предупреждение UBSan в
`ImGuizmo.cpp:1029-1031` (значение `4294967295`, прочитанное как
`OPERATION`); выполнение оно не прерывает.

---

## 7. Как устроен кадр (кратко)

```
gameScene()                                   (cada frame)
  ├─ getActiveCamera()                          → cámara activa (+ "ojo")
  ├─ dibujarViewportsPrevios()                  → pasada FBO por cámara con "pintar"
  │    ├─ bind FBO reutilizado + viewport 400x250 + glClear
  │    ├─ getViewMatrix/getProjectionMatrix(400/250)
  │    └─ dibujarEscena(view, proj, ojo)        → escena + marcadores (menos el ojo)
  ├─ RenderTarget::unbind() + glViewport(0,0,fbW,fbH)
  ├─ dibujarEscena(view, proj, activeCameraObject)  ← pasada principal (ventana)
  ├─ picking + gizmo ImGuizmo (sobremirada)
  └─ si isEditorActivo():
       GUI()
         ├─ pintarViewportsGUI()                → ventanas "Vista previa: <nombre>"
         └─ pintarVentanaCamaras()              → ventana "Cámaras"
```

- **Предпросмотры** рендерятся на каждом кадре (дешёвый проход 400×250);
  **окна** рисуются только при активном редакторе.
- Основной проход всегда возвращается к framebuffer 0 с полным вьюпортом, чтобы
  работа с FBO не портила главное окно.

---

## 8. Проверка и воспроизведение

**Сборка (Debug с санитайзерами, важная деталь):** CMake по умолчанию
включает AddressSanitizer + UBSan — так и был пойман переполнение из §6.2.

```bash
cmake --build build --target FunshiEngineGL -j4
```

> Историческая заметка: для воспроизведения этих ошибок временно
> использовалась диагностическая инструментовка (принудительная камера при
> запуске и зонд пикселей, управляемый переменными окружения). Обе ветки были
> откатаны, и в итоговом коде их нет; исправления проверены санитайзерами
> сборки Debug.

---

## 9. Созданные / изменённые файлы

| Файл | Изменение |
|---|---|
| `src/Rendering/RenderTarget.h` / `.cpp` | **Новые.** FBO для рендера в текстуру с указателями `glfwGetProcAddress`. |
| `FunshiEngineGL/FunshiEngineGL.vcxproj` / `.filters` | **Удалён.** Содержал абсолютные пути с другой машины (`glad.c` в папке загрузок), а CMake и так генерирует проекты Visual Studio: достаточно `.sln` из сборки. |
| `src/Objetos/Componentes/CameraComponent.h` / `.cpp` | Камера как компонент + флаг `pintar`. |
| `src/GUI/ObjetosGUI/Camera/SettingsCamera.h` / `.cpp` (и регистрация в GUI) | Инспектирует `CameraComponent`, показывает FOV / плоскости / speed и флажок предпросмотра. |
| `src/Objetos/Componentes/ComponentFactory.cpp` | Принимает `"CameraComponent"` (исправление §6.1). |
| `src/Scenes/GameScene.h` / `.cpp` | `dibujarEscena`/`dibujar*ConOjo` с глазом; `dibujarViewportsPrevios`; `pintarViewportsGUI`; `pintarVentanaCamaras`; `getActiveCamera`/`setActiveCamera`/`agregarCamaraEnVistaActiva`; маркер с `vFrustum[8][3]` (исправление §6.2); проход предпросмотра с `glClear` (исправление §6.3). `GUI()` возвращён в заголовок. |
| `src/Rendering/RenderTarget.cpp` | `glDrawBuffer`/`glReadBuffer` в `bind()` (исправление §6.3). |

---

## 10. Использование (порядок работы в редакторе)

1. Открыть редактор и нажать `E` (меню/редактор активен → появляются окно
   «Камеры» и предпросмотры).
2. Выставить текущий вид (WASD + мышь в стиле FPS).
3. В «Камерах» → **Добавить камеру**: в этом положении/ориентации создаётся
   пустой объект с камерой, он остаётся выбранным (двигается гизмо: `1`/`T` —
   перемещение, `2`/`R` — вращение, `3`/`U` — масштаб), его предпросмотр
   «Предпросмотр: Camara N» появляется включённым, и он становится активной
   камерой.
4. **Использовать** на другой камере → навигация и основной вид переходят на
   неё.
5. **Предпросмотр** (флажок) → включает/выключает каждое окно предпросмотра.
6. **Удалить** → удаляет камеру (и её окно).
7. При закрытии сцена сохраняется автоматически, при открытии — загружается
   (без порчи).

---

## 11. Нерешённое / возможные следующие шаги

- [ ] Связать окно предпросмотра с **выбором**: щелчок внутри предпросмотра
      выбирает эту камеру (сейчас окно пассивное).
- [ ] Показывать окна предпросмотра во время игры как «монитор камер»: проход
      FBO и так выполняется на каждом кадре, но окна рисуются только при
      активном редакторе.
- [ ] Убрать «висячий» `glEndList()` в `mallaScene`.
- [ ] Версионирование/проверка двоичной сериализации (предотвратило бы
      рассинхронизацию вроде §6.1 при будущих изменениях компонентов).

> Решено после этого этапа: предупреждение UBSan в `ImGuizmo` (недопустимая
> операция 4294967295) исправлено инициализацией `mOperation` в начале
> `Manipulate`; физика больше не симулируется вне режима Play; гизмо больше не
> даёт визуального двоения с каркасом коллайдера.
