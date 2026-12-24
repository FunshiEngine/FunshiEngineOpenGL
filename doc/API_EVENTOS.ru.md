# Глобальный API событий и уведомлений о столкновениях

[Español](API_EVENTOS.md) · [English](API_EVENTOS.en.md) · [Português](API_EVENTOS.pt.md) · **Русский** · [Deutsch](API_EVENTOS.de.md) · [日本語](API_EVENTOS.ja.md)

FunshiEngine предоставляет нативную глобальную систему событий на C++ (`EventosScript`), доступную из скриптов Java и Kotlin через публичные классы `Eventos`, `Evento`, `EventoColision` и `FiltroColision`.

Любой скрипт может подписываться на события движка (столкновения между GameObject или смену сцен) и публиковать или получать пользовательские события без привязки к исходным GameObject.

## 1. Публичные классы API

### `Eventos`

| Константа / Метод | Описание |
|---|---|
| `Eventos.COLISION_INICIO` (`"ColisionInicio"`) | Начало контакта между двумя коллайдерами (с RigidBody или без него; без RigidBody физический отклик не применяется). |
| `Eventos.COLISION_PERSISTENCIA` (`"ColisionPersistencia"`) | Продолжение контакта между двумя коллайдерами. |
| `Eventos.COLISION_FIN` (`"ColisionFin"`) | Завершение контакта между двумя коллайдерами. |
| `Eventos.ESCENA_CARGADA` (`"EscenaCargada"`) | Движок завершил загрузку и запуск сцены. |
| `Eventos.ESCENA_DESCARGADA` (`"EscenaDescargada"`) | Движок выгружает текущую сцену. |
| `Eventos.PASO_FIJO` (`"PasoFijo"`) | Начинается фиксированный подшаг физики (1/hz проекта); `datos` содержит длительность подшага в секундах. Для сил и логики в такт симуляции. |
| `Eventos.ORIGEN_MOTOR` (`1`) / `Eventos.ORIGEN_PERSONALIZADO` (`2`) | Различает внутренние события движка и пользовательские события скриптов. |
| `Eventos.suscribir(String nombre, AlEvento oyente)` | Подписка на общее или пользовательское событие, возвращает идентификатор (`long`). |
| `Eventos.suscribir(String nombre, long filtroObjeto, AlEvento oyente)` | Подписка с фильтрацией по дескриптору объекта-отправителя или участника. |
| `Eventos.suscribirUnico(String nombre, String clave, AlEvento oyente)` | Подписка без дубликатов для того же экземпляра скрипта и `clave`. |
| `Eventos.suscribirColision(String tipo, AlColisionar oyente)` | Подписка с типом `EventoColision` на `COLISION_INICIO`, `COLISION_PERSISTENCIA` или `COLISION_FIN`. |
| `Eventos.suscribirColision(String tipo, FiltroColision filtro, AlColisionar oyente)` | Подписка на столкновения с нативной фильтрацией в C++ до вызова JNI. |
| `Eventos.suscribirColisionUnico(String tipo, String clave, FiltroColision filtro, AlColisionar oyente)` | Подписка на столкновения с фильтром и дедупликацией по ключу. |
| `Eventos.alColisionInicio(...)` / `alColisionPersistencia(...)` / `alColisionFin(...)` | Прямые методы с `FiltroColision` и без него. |
| `Eventos.alPasoFijo(AlPasoFijo oyente)` | Сокращение: вызывает `oyente.paso(секунды)` на каждом фиксированном подшаге. В C++ — `alPasoFijo<MyScript, &MyScript::method>(this)`. |
| `Eventos.desuscribir(long idSuscripcion)` | Ручная отмена подписки. |
| `Eventos.publicar(String nombre [, String datos [, long emisor]])` | Публикация пользовательского события (`false`, если имя зарезервировано движком). |
| `Eventos.esEventoDelMotor(String nombre)` | Проверяет, принадлежит ли имя зарезервированным событиям движка. |
| `Eventos.objetoValido(long objeto)` | Проверяет, ссылается ли дескриптор на существующий GameObject в текущей сцене. |
| `Eventos.cantidadSuscriptores(String nombre)` | Число активных подписчиков на событие (или общее число при `""`). |

### `EventoColision`

- Поля: `nombre`, `tipo` (`INICIO`, `PERSISTENCIA`, `FIN`), `objetoA`, `objetoB`, `colliderA`, `colliderB`, `idObjetoA`, `idObjetoB`, `nombreA`, `nombreB`, `etiquetaA`, `etiquetaB`, `puntoX/Y/Z`, `normalX/Y/Z`, `impulso`, `esSensor`.
- Методы: `involucraObjeto(long)`, `involucraEtiqueta(String)`, `entreEtiquetas(String, String)`, `otroObjeto(long)`, `objetoConEtiqueta(String)`.

### `FiltroColision`

- `FiltroColision.todos()`
- `FiltroColision.porObjeto(long objeto)`
- `FiltroColision.porEtiqueta(String etiqueta)`
- `FiltroColision.entreEtiquetas(String etiquetaA, String etiquetaB)`

### `Evento`

- Поля: `nombre`, `origen`, `datos` (UTF-8), `emisor` (`long`), `colision` (`EventoColision` или `null`).
- Методы: `esDelMotor()`, `esPersonalizado()`, `esColision()`, `comoColision()`.

## 2. Использование из скриптов Java

### Подписка на столкновения и публикация событий

```java
public class GestorColisiones implements Comportamiento {
    private long subColision;

    @Override
    public void iniciar(long objeto) {
        FiltroColision filtro = FiltroColision.entreEtiquetas("EntidadA", "EntidadB");
        subColision = Eventos.alColisionInicio(filtro, this::procesarColision);
    }

    private void procesarColision(EventoColision ev) {
        long objetivo = ev.objetoConEtiqueta("EntidadB");
        long emisor = ev.objetoConEtiqueta("EntidadA");
        if (!Eventos.objetoValido(objetivo) || !Eventos.objetoValido(emisor)) return;

        String nombre = Nativo.nombre(objetivo);
        Eventos.publicar("EventoPersonalizado", "{\"objetivo\":\"" + nombre + "\"}", emisor);
    }

    @Override
    public void actualizar(long objeto, double dt) {}

    @Override
    public void detener(long objeto) {
        Eventos.desuscribir(subColision);
    }
}
```

### Подписка на пользовательские события

```java
public class ReceptorEvento implements Comportamiento {
    private long subEvento;

    @Override
    public void iniciar(long objeto) {
        subEvento = Eventos.suscribirUnico("EventoPersonalizado", "clave_unica", this::alRecibir);
    }

    private void alRecibir(Evento ev) {
        Nativo.imprimir(ev.nombre + ": " + ev.datos);
    }

    @Override
    public void actualizar(long objeto, double dt) {}

    @Override
    public void detener(long objeto) {
        Eventos.desuscribir(subEvento);
    }
}
```

## 3. Жизненный цикл и гарантии

- **Автоматическая очистка:** все подписки привязаны к зарегистрировавшему их экземпляру скрипта. При остановке, перезагрузке или выгрузке скрипта движок автоматически удаляет слушатели и освобождает ссылки JNI.
- **Постоянные объекты между сценами:** скрипты на объектах с `Escena.mantenerEntreEscenas(obj, true)` сохраняют подписки при смене сцен; при завершении симуляции очищаются все глобальные подписки.
- **Порядок и реентерабельность:** коллбэки выполняются в главном потоке в детерминированном порядке FIFO. Изменение подписок во время рассылки безопасно, а глубина рекурсии ограничена.
- **Разделение источника:** `Eventos.publicar(...)` отклоняет зарезервированные имена движка (`ColisionInicio`, `ColisionPersistencia`, `ColisionFin`, `EscenaCargada`, `EscenaDescargada`, `PasoFijo`).
