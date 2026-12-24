# Editor control channel

[Español](CANAL_CONTROL_EDITOR.md) · **English** · [Português](CANAL_CONTROL_EDITOR.pt.md) · [Русский](CANAL_CONTROL_EDITOR.ru.md) · [Deutsch](CANAL_CONTROL_EDITOR.de.md) · [日本語](CANAL_CONTROL_EDITOR.ja.md)

The running editor listens for requests from local tools (the CLI, an agent, a
test script) to drive Play mode and Debugging without touching the window:
start, pause, step frames, press keys, move the mouse, take screenshots and
read the console.

---

## 1. Turning it on and off

- The editor opens the channel at startup. Nothing needs to be configured.
- `FUNSHI_CONTROL_EDITOR=0` in the environment keeps it off.
- An exported game never opens the channel.

---

## 2. Registry and security

When the channel opens, the editor writes `<FUNSHI_HOME>/registry/engine-control.json`
(the same ecosystem registry folder the CLI uses):

```json
{
  "tool": "engine-control",
  "protocol": 1,
  "host": "127.0.0.1",
  "port": 50123,
  "token": "32 hexadecimal characters",
  "pid": 12345,
  "version": "0.6.37"
}
```

- It only listens on `127.0.0.1`, on a UDP port chosen by the system.
- The token is random (128 bits) and changes on every start. Only the user can
  read the file.
- A request without the right token gets no answer at all.
- When the editor closes normally the file is deleted. If the process dies, the
  file stays; tools check the `pid` before using it.

---

## 3. Protocol

Each request and each response is a single JSON datagram (at most 60 KiB):

```json
{"version": 1, "token": "…", "id": "7", "cmd": "step", "args": {"frames": 30}}
{"version": 1, "id": "7", "ok": true, "result": {"state": "playing", "paused": true, "framesRun": 30}}
```

- `id` is free-form and comes back unchanged in the response.
- On error: `"ok": false` and `"error": {"code": "…", "message": "…"}`.
- Requests are handled at the start of each editor frame, up to 64 per frame.

---

## 4. Commands

| Command | Arguments | What it does |
|---|---|---|
| `status` | — | State: `menu`, `editing`, `debugging` or `playing`; `paused`, project, scene, frame, held keys |
| `play` / `debug` | — | Starts Play mode or Debugging (like the button or F5) |
| `pause` / `resume` | — | Pauses or resumes (F6) |
| `stop` | — | Stops the simulation and goes back to editing (F7) |
| `reset` | — | Restarts the simulation from the scene's initial state |
| `step` | `frames` (1 to 10000) | Runs that many frames and pauses again |
| `keys` | `hold`, `tap`, `release` (lists of names), `releaseAll` | Keys for scripts, with the same names they use (`W`, `SPACE`, `LEFT_SHIFT`…) |
| `mouse` | `dx`, `dy`, `button` (`left`, `right`, `middle` or 0 to 7), `action` (`press`, `release`, `click`) | Mouse movement and buttons for scripts |
| `screenshot` | `path` (absolute path) | Saves a PNG of the window as it looks |
| `console` | `limit` (1 to 500), `module` (default `Script`; empty = all), `contains`, `since` (`play`, `session`, `all`) | Latest console lines |
| `stats` | — | Performance counters: `frame` (last frame) and `average` (average of up to 60) with draw calls, triangles, drawn and culled objects, shadow passes and meshes, frame, draw and physics ms, and active bodies, sleeping bodies and broadphase pairs; `otherDrawCalls` counts the editor previews; `clusters`, the pieces of large meshes drawn and culled (`dibujado.clusteres`); `graphics`, the actual OpenGL version and whether compute, indirect draw, multi-draw and async readback are available |

`play`, `debug`, `pause`, `resume` and `stop` also return `changed`.

---

## 5. Frames, keys and screenshots

- `step` answers when the requested frames are done. While it runs, the other
  commands (except `status` and `console`) return `busy`.
- A key or button sent with `tap`/`click` is released after a frame in which the
  simulation ran: a script sees it pressed once even if requested while paused.
- Held keys are released automatically when the simulation stops.
- `screenshot` reads the frame's finished image, before it is shown.
- `console` with `since=play` (the default) only shows the last simulation; the
  log also keeps earlier sessions (`since=all`).

---

## 6. Errors

| Code | When |
|---|---|
| `invalid_json`, `invalid_request`, `unsupported_version` | Malformed request or another protocol version |
| `unknown_command`, `invalid_args`, `invalid_key` | Unknown command, arguments or key name |
| `not_in_editor` | No project is open (`menu` state) |
| `not_simulating` | The command needs Play mode or Debugging |
| `busy` | A `step` is in progress |
| `simulation_stopped` | The simulation stopped during a `step` |
| `capture_failed` | The screenshot could not be read or saved |
| `editor_closing` | The editor closed with the request pending |
| `unavailable` | The editor is not ready yet or the scene has no script input |

---

## 7. Using it from the CLI

FunshiEngineCLI has one command for each (`editor.status`, `editor.play`,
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

With no editor open, the CLI answers `editor_not_running`.
