# Logs

[Español](README.md) · **English** · [Português](README.pt.md) · [Русский](README.ru.md) · [Deutsch](README.de.md) · [日本語](README.ja.md)

The app writes a `FunshiEngineGL_YYYYMMDD_HHMMSS.log` file here on every
start (startup header + GPU diagnostics + render `[diag]` messages +
errors). The name carries a UTC timestamp.

- At runtime the logs are written to the `logs/` folder **next to the executable**
  (with the usual builds: `build/logs/`).
- This repository folder is kept as a reference/placeholder; the `.log` files
  are runtime artifacts and are not versioned.
