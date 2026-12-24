# Global Events and Collision Notifications API

[Español](API_EVENTOS.md) · **English** · [Português](API_EVENTOS.pt.md) · [Русский](API_EVENTOS.ru.md) · [Deutsch](API_EVENTOS.de.md) · [日本語](API_EVENTOS.ja.md)

FunshiEngine provides a native C++ global event system (`EventosScript`) exposed to Java and Kotlin scripts through the public classes `Eventos`, `Evento`, `EventoColision`, and `FiltroColision`.

Any script can listen to engine events (collisions between GameObjects or scene transitions) and publish or receive custom events without being attached to the GameObjects that originate the event.

## 1. Public API classes

### `Eventos`

| Constant / Method | Description |
|---|---|
| `Eventos.COLISION_INICIO` (`"ColisionInicio"`) | Contact begins between two colliders (with or without RigidBody; without RigidBody no physical response is applied). |
| `Eventos.COLISION_PERSISTENCIA` (`"ColisionPersistencia"`) | Contact continues between two colliders. |
| `Eventos.COLISION_FIN` (`"ColisionFin"`) | Contact ends between two colliders. |
| `Eventos.ESCENA_CARGADA` (`"EscenaCargada"`) | The engine finished loading and starting a scene. |
| `Eventos.ESCENA_DESCARGADA` (`"EscenaDescargada"`) | The engine is about to unload the current scene. |
| `Eventos.PASO_FIJO` (`"PasoFijo"`) | A fixed physics substep starts (1/hz of the project); `datos` holds the substep seconds. For forces and logic in step with the simulation. |
| `Eventos.ORIGEN_MOTOR` (`1`) / `Eventos.ORIGEN_PERSONALIZADO` (`2`) | Distinguishes internal engine events from script-published events. |
| `Eventos.suscribir(String nombre, AlEvento oyente)` | Subscribes to a general or custom event and returns a subscription ID (`long`). |
| `Eventos.suscribir(String nombre, long filtroObjeto, AlEvento oyente)` | Subscribes while filtering by emitter or participating object handle. |
| `Eventos.suscribirUnico(String nombre, String clave, AlEvento oyente)` | Subscribes while deduplicating by script instance and `clave`. |
| `Eventos.suscribirColision(String tipo, AlColisionar oyente)` | Subscribes with `EventoColision` to `COLISION_INICIO`, `COLISION_PERSISTENCIA`, or `COLISION_FIN`. |
| `Eventos.suscribirColision(String tipo, FiltroColision filtro, AlColisionar oyente)` | Subscribes to collisions using native C++ filtering before crossing JNI. |
| `Eventos.suscribirColisionUnico(String tipo, String clave, FiltroColision filtro, AlColisionar oyente)` | Collision subscription with filter and key deduplication. |
| `Eventos.alColisionInicio(...)` / `alColisionPersistencia(...)` / `alColisionFin(...)` | Direct helpers with and without `FiltroColision`. |
| `Eventos.alPasoFijo(AlPasoFijo oyente)` | Shortcut: calls `oyente.paso(seconds)` on every fixed substep. In C++, `alPasoFijo<MyScript, &MyScript::method>(this)`. |
| `Eventos.desuscribir(long idSuscripcion)` | Manually cancels a subscription. |
| `Eventos.publicar(String nombre [, String datos [, long emisor]])` | Publishes a custom event (`false` if the name is reserved by the engine). |
| `Eventos.esEventoDelMotor(String nombre)` | Returns whether the name belongs to a reserved engine event. |
| `Eventos.objetoValido(long objeto)` | Returns whether the handle refers to a live GameObject in the current scene. |
| `Eventos.cantidadSuscriptores(String nombre)` | Number of active subscribers for that event (or total if `""`). |

### `EventoColision`

- Fields: `nombre`, `tipo` (`INICIO`, `PERSISTENCIA`, `FIN`), `objetoA`, `objetoB`, `colliderA`, `colliderB`, `idObjetoA`, `idObjetoB`, `nombreA`, `nombreB`, `etiquetaA`, `etiquetaB`, `puntoX/Y/Z`, `normalX/Y/Z`, `impulso`, `esSensor`.
- Methods: `involucraObjeto(long)`, `involucraEtiqueta(String)`, `entreEtiquetas(String, String)`, `otroObjeto(long)`, `objetoConEtiqueta(String)`.

### `FiltroColision`

- `FiltroColision.todos()`
- `FiltroColision.porObjeto(long objeto)`
- `FiltroColision.porEtiqueta(String etiqueta)`
- `FiltroColision.entreEtiquetas(String etiquetaA, String etiquetaB)`

### `Evento`

- Fields: `nombre`, `origen`, `datos` (UTF-8), `emisor` (`long`), `colision` (`EventoColision` or `null`).
- Methods: `esDelMotor()`, `esPersonalizado()`, `esColision()`, `comoColision()`.

## 2. Usage from Java scripts

### Subscribing to collisions and publishing events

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

### Subscribing to custom events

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

## 3. Lifecycle and guarantees

- **Automatic cleanup:** all subscriptions are owned by the script instance that registered them. When the script is stopped, reloaded, or unloaded, the engine automatically removes its listeners and releases JNI references.
- **Persistent objects across scenes:** scripts on objects marked with `Escena.mantenerEntreEscenas(obj, true)` keep their subscriptions across scene changes; all global subscriptions are cleared when simulation ends.
- **Order and reentrancy:** callbacks execute on the main thread in deterministic FIFO order. Subscribing or unsubscribing during dispatch is safe and recursion depth is bounded.
- **Origin separation:** `Eventos.publicar(...)` rejects reserved engine event names (`ColisionInicio`, `ColisionPersistencia`, `ColisionFin`, `EscenaCargada`, `EscenaDescargada`, `PasoFijo`).
