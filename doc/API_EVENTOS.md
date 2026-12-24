# API Global de Eventos y Notificaciones de Colisión

**Español** · [English](API_EVENTOS.en.md) · [Português](API_EVENTOS.pt.md) · [Русский](API_EVENTOS.ru.md) · [Deutsch](API_EVENTOS.de.md) · [日本語](API_EVENTOS.ja.md)

FunshiEngine provee un sistema global de eventos nativo en C++ (`EventosScript`) expuesto a scripts Java y Kotlin mediante las clases públicas `Eventos`, `Evento`, `EventoColision` y `FiltroColision`.

Cualquier script puede escuchar eventos del motor (colisiones entre GameObjects o cambios de escena) y publicar o recibir eventos personalizados sin estar montado sobre los GameObjects que originan el evento.

## 1. Clases públicas de la API

### `Eventos`

| Constante / Método | Descripción |
|---|---|
| `Eventos.COLISION_INICIO` (`"ColisionInicio"`) | Comienza el contacto entre dos colliders (con o sin RigidBody; sin RigidBody no aplica respuesta física). |
| `Eventos.COLISION_PERSISTENCIA` (`"ColisionPersistencia"`) | Continúa el contacto entre dos colliders. |
| `Eventos.COLISION_FIN` (`"ColisionFin"`) | Termina el contacto entre dos colliders. |
| `Eventos.ESCENA_CARGADA` (`"EscenaCargada"`) | El motor terminó de cargar e inicializar una escena. |
| `Eventos.ESCENA_DESCARGADA` (`"EscenaDescargada"`) | El motor va a descargar la escena actual. |
| `Eventos.PASO_FIJO` (`"PasoFijo"`) | Empieza un subpaso fijo de la física (1/hz del proyecto); `datos` trae los segundos del subpaso. Para fuerzas y lógica al ritmo de la simulación. |
| `Eventos.ORIGEN_MOTOR` (`1`) / `Eventos.ORIGEN_PERSONALIZADO` (`2`) | Distingue eventos internos del motor de eventos publicados por scripts. |
| `Eventos.suscribir(String nombre, AlEvento oyente)` | Suscribe a un evento general o personalizado y devuelve un identificador (`long`). |
| `Eventos.suscribir(String nombre, long filtroObjeto, AlEvento oyente)` | Suscribe filtrando por handle de objeto emisor o participante. |
| `Eventos.suscribirUnico(String nombre, String clave, AlEvento oyente)` | Suscribe evitando duplicados para la misma instancia de script y `clave`. |
| `Eventos.suscribirColision(String tipo, AlColisionar oyente)` | Suscribe con tipo `EventoColision` a `COLISION_INICIO`, `COLISION_PERSISTENCIA` o `COLISION_FIN`. |
| `Eventos.suscribirColision(String tipo, FiltroColision filtro, AlColisionar oyente)` | Suscribe a colisiones aplicando filtrado nativo en C++ antes de cruzar JNI. |
| `Eventos.suscribirColisionUnico(String tipo, String clave, FiltroColision filtro, AlColisionar oyente)` | Suscripción de colisión con filtro y deduplicación por clave. |
| `Eventos.alColisionInicio(...)` / `alColisionPersistencia(...)` / `alColisionFin(...)` | Métodos directos con y sin `FiltroColision`. |
| `Eventos.alPasoFijo(AlPasoFijo oyente)` | Atajo: llama a `oyente.paso(segundos)` en cada subpaso fijo. En C++, `alPasoFijo<MiScript, &MiScript::metodo>(this)`. |
| `Eventos.desuscribir(long idSuscripcion)` | Cancela una suscripción manualmente. |
| `Eventos.publicar(String nombre [, String datos [, long emisor]])` | Publica un evento personalizado (`false` si el nombre está reservado al motor). |
| `Eventos.esEventoDelMotor(String nombre)` | Indica si el nombre corresponde a un evento reservado del motor. |
| `Eventos.objetoValido(long objeto)` | Indica si el handle corresponde a un GameObject activo en la escena actual. |
| `Eventos.cantidadSuscriptores(String nombre)` | Cantidad de suscriptores activos para ese evento (o total si `""`). |

### `EventoColision`

- Campos: `nombre`, `tipo` (`INICIO`, `PERSISTENCIA`, `FIN`), `objetoA`, `objetoB`, `colliderA`, `colliderB`, `idObjetoA`, `idObjetoB`, `nombreA`, `nombreB`, `etiquetaA`, `etiquetaB`, `puntoX/Y/Z`, `normalX/Y/Z`, `impulso`, `esSensor`.
- Métodos: `involucraObjeto(long)`, `involucraEtiqueta(String)`, `entreEtiquetas(String, String)`, `otroObjeto(long)`, `objetoConEtiqueta(String)`.

### `FiltroColision`

- `FiltroColision.todos()`
- `FiltroColision.porObjeto(long objeto)`
- `FiltroColision.porEtiqueta(String etiqueta)`
- `FiltroColision.entreEtiquetas(String etiquetaA, String etiquetaB)`

### `Evento`

- Campos: `nombre`, `origen`, `datos` (UTF-8), `emisor` (`long`), `colision` (`EventoColision` o `null`).
- Métodos: `esDelMotor()`, `esPersonalizado()`, `esColision()`, `comoColision()`.

## 2. Uso desde scripts Java

### Suscripción a colisiones y publicación de eventos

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

### Suscripción a eventos personalizados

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

## 3. Ciclo de vida y garantías

- **Limpieza automática:** todas las suscripciones quedan asociadas a la instancia de script que las registró. Al detener, recargar o descargar el script, el motor cancela y libera sus oyentes y referencias JNI automáticamente.
- **Objetos persistentes entre escenas:** los scripts pertenecientes a objetos marcados con `Escena.mantenerEntreEscenas(obj, true)` conservan sus suscripciones al cambiar de escena; al finalizar la simulación se liberan todas las suscripciones globales.
- **Orden y reentrancia:** los callbacks se ejecutan en el hilo principal en orden FIFO determinista. Suscribir o desuscribir durante una emisión es seguro y la profundidad recursiva está acotada.
- **Separación de origen:** `Eventos.publicar(...)` rechaza nombres reservados del motor (`ColisionInicio`, `ColisionPersistencia`, `ColisionFin`, `EscenaCargada`, `EscenaDescargada`, `PasoFijo`).
