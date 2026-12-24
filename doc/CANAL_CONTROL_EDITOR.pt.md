# Canal de controle do editor

[Español](CANAL_CONTROL_EDITOR.md) · [English](CANAL_CONTROL_EDITOR.en.md) · **Português** · [Русский](CANAL_CONTROL_EDITOR.ru.md) · [Deutsch](CANAL_CONTROL_EDITOR.de.md) · [日本語](CANAL_CONTROL_EDITOR.ja.md)

O editor aberto escuta pedidos de ferramentas locais (a CLI, um agente, um
script de testes) para controlar o modo Jogo e a Depuração sem tocar na janela:
iniciar, pausar, avançar quadros, apertar teclas, mover o mouse, tirar capturas
e ler o console.

---

## 1. Ativar e desativar

- O editor abre o canal ao iniciar. Não é preciso configurar nada.
- `FUNSHI_CONTROL_EDITOR=0` no ambiente o mantém desligado.
- Um jogo exportado nunca abre o canal.

---

## 2. Registro e segurança

Ao abrir o canal, o editor escreve `<FUNSHI_HOME>/registry/engine-control.json`
(a mesma pasta de registros do ecossistema que a CLI usa):

```json
{
  "tool": "engine-control",
  "protocol": 1,
  "host": "127.0.0.1",
  "port": 50123,
  "token": "32 caracteres hexadecimais",
  "pid": 12345,
  "version": "0.6.37"
}
```

- Escuta apenas em `127.0.0.1`, numa porta UDP escolhida pelo sistema.
- O token é aleatório (128 bits) e muda a cada início. Só o usuário pode ler o
  arquivo.
- Um pedido sem o token correto não recebe resposta nenhuma.
- Ao fechar o editor normalmente o arquivo é apagado. Se o processo morrer, o
  arquivo fica; as ferramentas verificam o `pid` antes de usá-lo.

---

## 3. Protocolo

Cada pedido e cada resposta é um único datagrama JSON (no máximo 60 KiB):

```json
{"version": 1, "token": "…", "id": "7", "cmd": "step", "args": {"frames": 30}}
{"version": 1, "id": "7", "ok": true, "result": {"state": "playing", "paused": true, "framesRun": 30}}
```

- `id` é livre e volta igual na resposta.
- Com erro: `"ok": false` e `"error": {"code": "…", "message": "…"}`.
- Os pedidos são atendidos no começo de cada quadro do editor, até 64 por quadro.

---

## 4. Comandos

| Comando | Argumentos | O que faz |
|---|---|---|
| `status` | — | Estado: `menu`, `editing`, `debugging` ou `playing`; `paused`, projeto, cena, quadro, teclas mantidas |
| `play` / `debug` | — | Inicia o modo Jogo ou a Depuração (como o botão ou F5) |
| `pause` / `resume` | — | Pausa ou retoma (F6) |
| `stop` | — | Para a simulação e volta a editar (F7) |
| `reset` | — | Reinicia a simulação no estado inicial da cena |
| `step` | `frames` (1 a 10000) | Roda essa quantidade de quadros e pausa de novo |
| `keys` | `hold`, `tap`, `release` (listas de nomes), `releaseAll` | Teclas para os scripts, com os mesmos nomes que eles usam (`W`, `SPACE`, `LEFT_SHIFT`…) |
| `mouse` | `dx`, `dy`, `button` (`left`, `right`, `middle` ou 0 a 7), `action` (`press`, `release`, `click`) | Movimento e botões do mouse para os scripts |
| `screenshot` | `path` (caminho absoluto) | Salva um PNG da janela como ela aparece |
| `console` | `limit` (1 a 500), `module` (padrão `Script`; vazio = todos), `contains`, `since` (`play`, `session`, `all`) | Últimas linhas do console |
| `stats` | — | Contadores de desempenho: `frame` (último quadro) e `average` (média de até 60) com chamadas de desenho, triângulos, objetos desenhados e descartados, passadas e malhas de sombra, ms de quadro, desenho e física, e corpos ativos, dormindo e pares da fase ampla; `otherDrawCalls` conta as pré-visualizações do editor; `clusters`, os pedaços de malhas grandes desenhados e descartados (`dibujado.clusteres`); `graphics`, a versão real do OpenGL e se há computação, desenho indireto, multidesenho e leitura assíncrona |

`play`, `debug`, `pause`, `resume` e `stop` também devolvem `changed`.

---

## 5. Quadros, teclas e capturas

- `step` responde quando os quadros pedidos terminam. Enquanto avança, os outros
  comandos (exceto `status` e `console`) devolvem `busy`.
- Uma tecla ou botão com `tap`/`click` é solto depois de um quadro em que a
  simulação rodou: um script o vê apertado uma vez mesmo se pedido em pausa.
- As teclas mantidas são soltas sozinhas ao parar a simulação.
- `screenshot` lê a imagem já desenhada do quadro, antes de mostrá-la.
- `console` com `since=play` (padrão) mostra só a última simulação; o registro
  também guarda sessões anteriores (`since=all`).

---

## 6. Erros

| Código | Quando |
|---|---|
| `invalid_json`, `invalid_request`, `unsupported_version` | Pedido malformado ou de outra versão do protocolo |
| `unknown_command`, `invalid_args`, `invalid_key` | Comando, argumentos ou nome de tecla desconhecidos |
| `not_in_editor` | Não há projeto aberto (estado `menu`) |
| `not_simulating` | O comando precisa do modo Jogo ou da Depuração |
| `busy` | Há um `step` em andamento |
| `simulation_stopped` | A simulação parou durante um `step` |
| `capture_failed` | Não foi possível ler ou salvar a captura |
| `editor_closing` | O editor fechou com o pedido pendente |
| `unavailable` | O editor ainda não está pronto ou a cena não tem entrada para scripts |

---

## 7. Uso pela CLI

A FunshiEngineCLI tem um comando para cada um (`editor.status`, `editor.play`,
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

Sem editor aberto, a CLI responde `editor_not_running`.
