# API Global de Eventos e Notificações de Colisão

[Español](API_EVENTOS.md) · [English](API_EVENTOS.en.md) · **Português** · [Русский](API_EVENTOS.ru.md) · [Deutsch](API_EVENTOS.de.md) · [日本語](API_EVENTOS.ja.md)

O FunshiEngine fornece um sistema global de eventos nativo em C++ (`EventosScript`) exposto para scripts Java e Kotlin por meio das classes públicas `Eventos`, `Evento`, `EventoColision` e `FiltroColision`.

Qualquer script pode escutar eventos do motor (colisões entre GameObjects ou trocas de cena) e publicar ou receber eventos personalizados sem estar associado aos GameObjects que originam o evento.

## 1. Classes públicas da API

### `Eventos`

| Constante / Método | Descrição |
|---|---|
| `Eventos.COLISION_INICIO` (`"ColisionInicio"`) | Início do contato entre dois colliders (com ou sem RigidBody; sem RigidBody não aplica resposta física). |
| `Eventos.COLISION_PERSISTENCIA` (`"ColisionPersistencia"`) | Continuação do contato entre dois colliders. |
| `Eventos.COLISION_FIN` (`"ColisionFin"`) | Fim do contato entre dois colliders. |
| `Eventos.ESCENA_CARGADA` (`"EscenaCargada"`) | O motor terminou de carregar e iniciar uma cena. |
| `Eventos.ESCENA_DESCARGADA` (`"EscenaDescargada"`) | O motor vai descarregar a cena atual. |
| `Eventos.PASO_FIJO` (`"PasoFijo"`) | Começa um subpasso fixo da física (1/hz do projeto); `datos` traz os segundos do subpasso. Para forças e lógica no ritmo da simulação. |
| `Eventos.ORIGEN_MOTOR` (`1`) / `Eventos.ORIGEN_PERSONALIZADO` (`2`) | Diferencia eventos internos do motor de eventos publicados por scripts. |
| `Eventos.suscribir(String nombre, AlEvento oyente)` | Inscreve em um evento geral ou personalizado e retorna um identificador (`long`). |
| `Eventos.suscribir(String nombre, long filtroObjeto, AlEvento oyente)` | Inscreve filtrando pelo handle do objeto emissor ou participante. |
| `Eventos.suscribirUnico(String nombre, String clave, AlEvento oyente)` | Inscreve evitando duplicatas para a mesma instância de script e `clave`. |
| `Eventos.suscribirColision(String tipo, AlColisionar oyente)` | Inscreve com tipo `EventoColision` em `COLISION_INICIO`, `COLISION_PERSISTENCIA` ou `COLISION_FIN`. |
| `Eventos.suscribirColision(String tipo, FiltroColision filtro, AlColisionar oyente)` | Inscreve em colisões aplicando filtragem nativa em C++ antes do JNI. |
| `Eventos.suscribirColisionUnico(String tipo, String clave, FiltroColision filtro, AlColisionar oyente)` | Inscrição de colisão com filtro e deduplicação por chave. |
| `Eventos.alColisionInicio(...)` / `alColisionPersistencia(...)` / `alColisionFin(...)` | Métodos diretos com e sem `FiltroColision`. |
| `Eventos.alPasoFijo(AlPasoFijo oyente)` | Atalho: chama `oyente.paso(segundos)` em cada subpasso fixo. Em C++, `alPasoFijo<MeuScript, &MeuScript::metodo>(this)`. |
| `Eventos.desuscribir(long idSuscripcion)` | Cancela manualmente uma inscrição. |
| `Eventos.publicar(String nombre [, String datos [, long emisor]])` | Publica um evento personalizado (`false` se o nome for reservado ao motor). |
| `Eventos.esEventoDelMotor(String nombre)` | Indica se o nome corresponde a um evento reservado do motor. |
| `Eventos.objetoValido(long objeto)` | Indica se o handle corresponde a um GameObject ativo na cena atual. |
| `Eventos.cantidadSuscriptores(String nombre)` | Quantidade de inscritos ativos para o evento (ou total se `""`). |

### `EventoColision`

- Campos: `nombre`, `tipo` (`INICIO`, `PERSISTENCIA`, `FIN`), `objetoA`, `objetoB`, `colliderA`, `colliderB`, `idObjetoA`, `idObjetoB`, `nombreA`, `nombreB`, `etiquetaA`, `etiquetaB`, `puntoX/Y/Z`, `normalX/Y/Z`, `impulso`, `esSensor`.
- Métodos: `involucraObjeto(long)`, `involucraEtiqueta(String)`, `entreEtiquetas(String, String)`, `otroObjeto(long)`, `objetoConEtiqueta(String)`.

### `FiltroColision`

- `FiltroColision.todos()`
- `FiltroColision.porObjeto(long objeto)`
- `FiltroColision.porEtiqueta(String etiqueta)`
- `FiltroColision.entreEtiquetas(String etiquetaA, String etiquetaB)`

### `Evento`

- Campos: `nombre`, `origen`, `datos` (UTF-8), `emisor` (`long`), `colision` (`EventoColision` ou `null`).
- Métodos: `esDelMotor()`, `esPersonalizado()`, `esColision()`, `comoColision()`.

## 2. Uso em scripts Java

### Inscrição em colisões e publicação de eventos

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

### Inscrição em eventos personalizados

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

## 3. Ciclo de vida e garantias

- **Limpeza automática:** todas as inscrições pertencem à instância do script que as registrou. Ao parar, recarregar ou descarregar o script, o motor remove os ouvintes e libera as referências JNI automaticamente.
- **Objetos persistentes entre cenas:** scripts em objetos marcados com `Escena.mantenerEntreEscenas(obj, true)` mantêm suas inscrições ao trocar de cena; ao encerrar a simulação todas as inscrições globais são removidas.
- **Ordem e reentrância:** os callbacks executam na thread principal em ordem FIFO determinística. Inscrever ou cancelar durante o despacho é seguro e a profundidade recursiva é limitada.
- **Separação de origem:** `Eventos.publicar(...)` rejeita nomes reservados do motor (`ColisionInicio`, `ColisionPersistencia`, `ColisionFin`, `EscenaCargada`, `EscenaDescargada`, `PasoFijo`).
