# Canal de control del editor

**Español** · [English](CANAL_CONTROL_EDITOR.en.md) · [Português](CANAL_CONTROL_EDITOR.pt.md) · [Русский](CANAL_CONTROL_EDITOR.ru.md) · [Deutsch](CANAL_CONTROL_EDITOR.de.md) · [日本語](CANAL_CONTROL_EDITOR.ja.md)

El editor abierto escucha pedidos de herramientas locales (la CLI, un agente, un
script de pruebas) para manejar el modo Juego y la Depuración sin tocar la
ventana: arrancar, pausar, avanzar cuadros, apretar teclas, mover el mouse,
sacar capturas y leer la consola.

---

## 1. Activar y desactivar

- El editor abre el canal al arrancar. No hace falta configurar nada.
- `FUNSHI_CONTROL_EDITOR=0` en el entorno lo deja apagado.
- Un juego exportado nunca abre el canal.

---

## 2. Registro y seguridad

Al abrir el canal, el editor escribe `<FUNSHI_HOME>/registry/engine-control.json`
(la misma carpeta de registros del ecosistema que usa la CLI):

```json
{
  "tool": "engine-control",
  "protocol": 1,
  "host": "127.0.0.1",
  "port": 50123,
  "token": "32 caracteres hexadecimales",
  "pid": 12345,
  "version": "0.6.37"
}
```

- Escucha solo en `127.0.0.1`, en un puerto UDP que elige el sistema.
- El token es aleatorio (128 bits) y cambia en cada arranque. El archivo solo lo
  puede leer el usuario.
- Un pedido sin el token correcto no recibe ninguna respuesta.
- Al cerrar el editor normalmente el archivo se borra. Si el proceso muere, el
  archivo queda; las herramientas comprueban el `pid` antes de usarlo.

---

## 3. Protocolo

Cada pedido y cada respuesta es un único datagrama JSON (como máximo 60 KiB):

```json
{"version": 1, "token": "…", "id": "7", "cmd": "step", "args": {"frames": 30}}
{"version": 1, "id": "7", "ok": true, "result": {"state": "playing", "paused": true, "framesRun": 30}}
```

- `id` es libre y vuelve igual en la respuesta.
- Con error: `"ok": false` y `"error": {"code": "…", "message": "…"}`.
- Los pedidos se atienden al comenzar cada cuadro del editor, hasta 64 por cuadro.

---

## 4. Comandos

| Comando | Argumentos | Qué hace |
|---|---|---|
| `status` | — | Estado: `menu`, `editing`, `debugging` o `playing`; `paused`, proyecto, escena, cuadro, teclas mantenidas |
| `play` / `debug` | — | Arranca el modo Juego o la Depuración (como el botón o F5) |
| `pause` / `resume` | — | Pausa o reanuda (F6) |
| `stop` | — | Detiene la simulación y vuelve a editar (F7) |
| `reset` | — | Reinicia la simulación al estado inicial de la escena |
| `step` | `frames` (1 a 10000) | Corre esa cantidad de cuadros y vuelve a pausar |
| `keys` | `hold`, `tap`, `release` (listas de nombres), `releaseAll` | Teclas para los scripts, con los mismos nombres que usan (`W`, `SPACE`, `LEFT_SHIFT`…) |
| `mouse` | `dx`, `dy`, `button` (`left`, `right`, `middle` o 0 a 7), `action` (`press`, `release`, `click`) | Movimiento y botones del mouse para los scripts |
| `screenshot` | `path` (ruta absoluta) | Guarda un PNG de la ventana tal como se ve |
| `console` | `limit` (1 a 500), `module` (por defecto `Script`; vacío = todos), `contains`, `since` (`play`, `session`, `all`) | Últimas líneas de la consola |
| `stats` | — | Contadores de rendimiento: `frame` (último cuadro) y `average` (promedio de hasta 60) con llamadas de dibujo, triángulos, objetos dibujados y descartados, pasadas y mallas de sombra, ms de cuadro, dibujo y física, y cuerpos activos, dormidos y pares de la fase ancha; `otherDrawCalls` cuenta las vistas previas del editor; `clusters`, los pedazos de mallas grandes dibujados y descartados (`dibujado.clusteres`); `graphics`, la versión real de OpenGL y si hay cómputo, dibujo indirecto, multidibujo y lectura asíncrona |

`play`, `debug`, `pause`, `resume` y `stop` devuelven además `changed`.

---

## 5. Cuadros, teclas y capturas

- `step` responde cuando terminan los cuadros pedidos. Mientras avanza, los demás
  comandos (salvo `status` y `console`) devuelven `busy`.
- Una tecla o un botón con `tap`/`click` se suelta después de un cuadro en que la
  simulación corrió: un script la ve apretada una vez aunque se pida en pausa.
- Las teclas mantenidas se sueltan solas al detener la simulación.
- `screenshot` lee la imagen ya dibujada del cuadro, antes de mostrarla.
- `console` con `since=play` (por defecto) muestra solo lo de la última simulación;
  el registro guarda también sesiones anteriores (`since=all`).

---

## 6. Errores

| Código | Cuándo |
|---|---|
| `invalid_json`, `invalid_request`, `unsupported_version` | Pedido mal armado o de otra versión del protocolo |
| `unknown_command`, `invalid_args`, `invalid_key` | Comando, argumentos o nombre de tecla desconocidos |
| `not_in_editor` | No hay proyecto abierto (estado `menu`) |
| `not_simulating` | El comando necesita el modo Juego o la Depuración |
| `busy` | Hay un `step` en curso |
| `simulation_stopped` | La simulación se detuvo durante un `step` |
| `capture_failed` | No se pudo leer o guardar la captura |
| `editor_closing` | El editor se cerró con el pedido pendiente |
| `unavailable` | El editor todavía no está listo o la escena no tiene entrada para scripts |

---

## 7. Uso desde la CLI

FunshiEngineCLI trae un comando por cada uno (`editor.status`, `editor.play`,
`editor.step`, `editor.keys`, `editor.screenshot`, `editor.console`…):

```bash
FunshiCLI editor.play
FunshiCLI editor.pause
FunshiCLI editor.keys hold=W
FunshiCLI editor.step frames=120
FunshiCLI editor.screenshot output=/tmp/captura.png
FunshiCLI editor.console contains="[Prueba]"
FunshiCLI editor.stop
```

Sin editor abierto, la CLI responde `editor_not_running`.
