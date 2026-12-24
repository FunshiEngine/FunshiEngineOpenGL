# Globale Ereignis- und Kollisionsbenachrichtigungs-API

[Español](API_EVENTOS.md) · [English](API_EVENTOS.en.md) · [Português](API_EVENTOS.pt.md) · [Русский](API_EVENTOS.ru.md) · **Deutsch** · [日本語](API_EVENTOS.ja.md)

FunshiEngine bietet ein natives globales Ereignissystem in C++ (`EventosScript`), das Java- und Kotlin-Skripten über die öffentlichen Klassen `Eventos`, `Evento`, `EventoColision` und `FiltroColision` zur Verfügung steht.

Jedes Skript kann Engine-Ereignisse (Kollisionen zwischen GameObjects oder Szenenwechsel) empfangen sowie benutzerdefinierte Ereignisse veröffentlichen und abonnieren, ohne an die auslösenden GameObjects gebunden zu sein.

## 1. Öffentliche API-Klassen

### `Eventos`

| Konstante / Methode | Beschreibung |
|---|---|
| `Eventos.COLISION_INICIO` (`"ColisionInicio"`) | Kontaktbeginn zwischen zwei Collidern (mit oder ohne RigidBody; ohne RigidBody erfolgt keine physikalische Reaktion). |
| `Eventos.COLISION_PERSISTENCIA` (`"ColisionPersistencia"`) | Fortdauernder Kontakt zwischen zwei Collidern. |
| `Eventos.COLISION_FIN` (`"ColisionFin"`) | Ende des Kontakts zwischen zwei Collidern. |
| `Eventos.ESCENA_CARGADA` (`"EscenaCargada"`) | Die Engine hat eine Szene vollständig geladen und gestartet. |
| `Eventos.ESCENA_DESCARGADA` (`"EscenaDescargada"`) | Die Engine entlädt die aktuelle Szene. |
| `Eventos.PASO_FIJO` (`"PasoFijo"`) | Ein fester Physik-Teilschritt beginnt (1/hz des Projekts); `datos` enthält die Sekunden des Teilschritts. Für Kräfte und Logik im Takt der Simulation. |
| `Eventos.ORIGEN_MOTOR` (`1`) / `Eventos.ORIGEN_PERSONALIZADO` (`2`) | Unterscheidet interne Engine-Ereignisse von Skript-Ereignissen. |
| `Eventos.suscribir(String nombre, AlEvento oyente)` | Abonniert ein allgemeines oder benutzerdefiniertes Ereignis und liefert eine ID (`long`). |
| `Eventos.suscribir(String nombre, long filtroObjeto, AlEvento oyente)` | Abonniert mit Filter auf das Handle des Senders oder beteiligten Objekts. |
| `Eventos.suscribirUnico(String nombre, String clave, AlEvento oyente)` | Abonniert ohne Duplikate für dieselbe Skriptinstanz und `clave`. |
| `Eventos.suscribirColision(String tipo, AlColisionar oyente)` | Abonniert typisiert mit `EventoColision` auf `COLISION_INICIO`, `COLISION_PERSISTENCIA` oder `COLISION_FIN`. |
| `Eventos.suscribirColision(String tipo, FiltroColision filtro, AlColisionar oyente)` | Abonniert Kollisionen mit nativer C++-Filterung vor dem JNI-Aufruf. |
| `Eventos.suscribirColisionUnico(String tipo, String clave, FiltroColision filtro, AlColisionar oyente)` | Kollisionsabonnement mit Filter und Schlüssel-Deduplizierung. |
| `Eventos.alColisionInicio(...)` / `alColisionPersistencia(...)` / `alColisionFin(...)` | Direkte Hilfsmethoden mit und ohne `FiltroColision`. |
| `Eventos.alPasoFijo(AlPasoFijo oyente)` | Abkürzung: ruft `oyente.paso(sekunden)` bei jedem festen Teilschritt auf. In C++ `alPasoFijo<MeinSkript, &MeinSkript::methode>(this)`. |
| `Eventos.desuscribir(long idSuscripcion)` | Beendet ein Abonnement manuell. |
| `Eventos.publicar(String nombre [, String datos [, long emisor]])` | Veröffentlicht ein benutzerdefiniertes Ereignis (`false` bei reservierten Engine-Namen). |
| `Eventos.esEventoDelMotor(String nombre)` | Prüft, ob der Name einem reservierten Engine-Ereignis entspricht. |
| `Eventos.objetoValido(long objeto)` | Prüft, ob das Handle auf ein aktives GameObject der aktuellen Szene verweist. |
| `Eventos.cantidadSuscriptores(String nombre)` | Anzahl aktiver Abonnenten für das Ereignis (oder gesamt bei `""`). |

### `EventoColision`

- Felder: `nombre`, `tipo` (`INICIO`, `PERSISTENCIA`, `FIN`), `objetoA`, `objetoB`, `colliderA`, `colliderB`, `idObjetoA`, `idObjetoB`, `nombreA`, `nombreB`, `etiquetaA`, `etiquetaB`, `puntoX/Y/Z`, `normalX/Y/Z`, `impulso`, `esSensor`.
- Methoden: `involucraObjeto(long)`, `involucraEtiqueta(String)`, `entreEtiquetas(String, String)`, `otroObjeto(long)`, `objetoConEtiqueta(String)`.

### `FiltroColision`

- `FiltroColision.todos()`
- `FiltroColision.porObjeto(long objeto)`
- `FiltroColision.porEtiqueta(String etiqueta)`
- `FiltroColision.entreEtiquetas(String etiquetaA, String etiquetaB)`

### `Evento`

- Felder: `nombre`, `origen`, `datos` (UTF-8), `emisor` (`long`), `colision` (`EventoColision` oder `null`).
- Methoden: `esDelMotor()`, `esPersonalizado()`, `esColision()`, `comoColision()`.

## 2. Verwendung in Java-Skripten

### Kollisionen abonnieren und Ereignisse veröffentlichen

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

### Benutzerdefinierte Ereignisse abonnieren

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

## 3. Lebenszyklus und Garantien

- **Automatische Bereinigung:** Alle Abonnements gehören zur registrierenden Skriptinstanz. Beim Stoppen, Neuladen oder Entladen entfernt die Engine Listener und JNI-Referenzen automatisch.
- **Persistente Objekte über Szenen hinweg:** Skripte auf Objekten mit `Escena.mantenerEntreEscenas(obj, true)` behalten ihre Abonnements bei Szenenwechseln; am Ende der Simulation werden alle globalen Abonnements geleert.
- **Reihenfolge und Reentranz:** Callbacks laufen im Hauptthread in deterministischer FIFO-Reihenfolge. Änderungen während der Verteilung sind sicher und die Rekursionstiefe ist begrenzt.
- **Herkunftstrennung:** `Eventos.publicar(...)` lehnt reservierte Engine-Ereignisnamen (`ColisionInicio`, `ColisionPersistencia`, `ColisionFin`, `EscenaCargada`, `EscenaDescargada`, `PasoFijo`) ab.
