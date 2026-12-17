# API Global de Eventos y Notificaciones de Colision (Java / Kotlin)

FunshiEngine provee un sistema global de eventos nativo en C++ (`EventosScript`) expuesto a scripts Java y Kotlin mediante las clases publicas `Eventos`, `Evento`, `EventoColision` y `FiltroColision`.

Cualquier script puede escuchar eventos del motor (como colisiones entre otros dos GameObjects o cambios de escena) y publicar/recibir eventos personalizados del juego **sin estar montado sobre los GameObjects que originan el evento**.

---

## 1. Clases publicas de la API

### `Eventos`

| Constante / Metodo | Descripcion |
|---|---|
| `Eventos.COLISION_INICIO` (`"ColisionInicio"`) | Comienza el contacto entre dos colliders con RigidBody activo. |
| `Eventos.COLISION_PERSISTENCIA` (`"ColisionPersistencia"`) | Continua el contacto entre dos colliders. |
| `Eventos.COLISION_FIN` (`"ColisionFin"`) | Termina el contacto entre dos colliders. |
| `Eventos.ESCENA_CARGADA` (`"EscenaCargada"`) | El motor termino de cargar y arrancar una escena. |
| `Eventos.ESCENA_DESCARGADA` (`"EscenaDescargada"`) | El motor va a descargar la escena actual. |
| `Eventos.ORIGEN_MOTOR` (`1`) / `Eventos.ORIGEN_PERSONALIZADO` (`2`) | Distingue eventos emitidos por el motor de eventos del juego. |
| `Eventos.suscribir(String nombre, AlEvento oyente)` | Suscribe a un evento general o personalizado. Devuelve `long` (`id > 0`). |
| `Eventos.suscribir(String nombre, long filtroObjeto, AlEvento oyente)` | Suscribe filtrando por handle de objeto emisor o participante. |
| `Eventos.suscribirUnico(String nombre, String clave, AlEvento oyente)` | Igual que `suscribir`, evitando duplicados para el mismo script y `clave`. |
| `Eventos.suscribirColision(String tipo, AlColisionar oyente)` | Suscribe con tipo `EventoColision` a `COLISION_INICIO/PERSISTENCIA/FIN`. |
| `Eventos.suscribirColision(String tipo, FiltroColision filtro, AlColisionar oyente)` | Suscribe a colisiones aplicando filtrado nativo en C++ antes de cruzar JNI. |
| `Eventos.suscribirColisionUnico(String tipo, String clave, FiltroColision filtro, AlColisionar oyente)` | Suscripcion de colision con filtro y deduplicacion por clave. |
| `Eventos.alColisionInicio(...)` / `alColisionPersistencia(...)` / `alColisionFin(...)` | Atajos ergonomicos (con y sin `FiltroColision`). |
| `Eventos.desuscribir(long idSuscripcion)` | Cancela una suscripcion manualmente. |
| `Eventos.publicar(String nombre [, String datos [, long emisor]])` | Publica un evento personalizado (`false` si el nombre esta reservado al motor). |
| `Eventos.esEventoDelMotor(String nombre)` | Indica si el nombre pertenece a un evento reservado del motor. |
| `Eventos.objetoValido(long objeto)` | Indica si el handle corresponde a un GameObject vivo en la escena actual. |
| `Eventos.cantidadSuscriptores(String nombre)` | Cantidad de suscriptores activos para ese evento (o total si `""`). |

### `EventoColision`
- Campos: `nombre`, `tipo` (`INICIO`, `PERSISTENCIA`, `FIN`), `objetoA`, `objetoB`, `colliderA`, `colliderB`, `idObjetoA`, `idObjetoB`, `nombreA`, `nombreB`, `etiquetaA`, `etiquetaB`, `puntoX/Y/Z`, `normalX/Y/Z`, `impulso`, `esSensor`.
- Utilidades: `involucraObjeto(long)`, `involucraEtiqueta(String)`, `entreEtiquetas(String, String)`, `otroObjeto(long)`, `objetoConEtiqueta(String)`.

### `FiltroColision`
- `FiltroColision.todos()`
- `FiltroColision.porObjeto(long objeto)`
- `FiltroColision.porEtiqueta(String etiqueta)`
- `FiltroColision.entreEtiquetas(String etiquetaA, String etiquetaB)` (coincide sin importar el orden A/B o B/A).

### `Evento`
- Campos: `nombre`, `origen`, `datos` (texto/JSON UTF-8), `emisor` (`long`), `colision` (`EventoColision` o `null`).
- Utilidades: `esDelMotor()`, `esPersonalizado()`, `esColision()`, `comoColision()`.

---

## 2. Ejemplo completo desacoplado (`Collision -> InventoryManager -> HUD / Audio`)

### Receptor de colisiones independiente (`InventoryManager.java`)
Este script vive en un objeto gestor (`GestorJuego`), **no** en el `Jugador` ni en el `Item`:

```java
public class InventoryManager implements Comportamiento {
    private long subColision;

    @Override
    public void iniciar(long objeto) {
        FiltroColision filtro = FiltroColision.entreEtiquetas("Jugador", "Item");
        subColision = Eventos.alColisionInicio(filtro, this::procesarColision);
    }

    private void procesarColision(EventoColision ev) {
        long item = ev.objetoConEtiqueta("Item");
        long jugador = ev.objetoConEtiqueta("Jugador");
        if (!Eventos.objetoValido(item) || !Eventos.objetoValido(jugador)) return;

        String nombreItem = Nativo.nombre(item);
        Nativo.destruirObjeto(item);
        Eventos.publicar("ItemRecogido", "{\"item\":\"" + nombreItem + "\"}", jugador);
    }

    @Override
    public void actualizar(long objeto, double dt) {}

    @Override
    public void detener(long objeto) {
        Eventos.desuscribir(subColision);
    }
}
```

### Receptores del evento personalizado (`HudManager.java` y `AudioManager.java`)

```java
public class HudManager implements Comportamiento {
    private long subItem;

    @Override
    public void iniciar(long objeto) {
        subItem = Eventos.suscribirUnico("ItemRecogido", "hud_item", this::alRecogerItem);
    }

    private void alRecogerItem(Evento ev) {
        Nativo.imprimir("HUD actualizado con: " + ev.datos);
    }

    @Override
    public void actualizar(long objeto, double dt) {}

    @Override
    public void detener(long objeto) {
        Eventos.desuscribir(subItem);
    }
}
```

---

## 3. Reglas de ciclo de vida y seguridad

- **Limpieza automatica:** todas las suscripciones quedan asociadas a la instancia de script que las creo. Al detener, recargar o descargar el script (por ejemplo, al cambiar de escena), el motor cancela y libera automaticamente sus listeners y referencias JNI aunque el script no llame a `desuscribir()`.
- **Objetos persistentes entre escenas:** los scripts en objetos marcados con `Escena.mantenerEntreEscenas(obj, true)` conservan sus suscripciones al pasar a otra escena; al terminar Play se limpian todas las suscripciones globales.
- **Orden y reentrancia:** los oyentes se ejecutan en el hilo principal en orden FIFO determinista. Suscribir o desuscribir dentro de un callback es seguro. La profundidad de emision recursiva esta acotada para evitar bucles infinitos.
- **Eventos del motor vs personalizados:** `Eventos.publicar(...)` rechaza nombres reservados del motor (`ColisionInicio`, `ColisionPersistencia`, `ColisionFin`, `EscenaCargada`, `EscenaDescargada`), garantizando integridad entre eventos nativos y del juego.
