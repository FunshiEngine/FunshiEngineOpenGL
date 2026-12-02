# Logs

[Español](README.md) · [English](README.en.md) · **Português** · [Русский](README.ru.md) · [Deutsch](README.de.md) · [日本語](README.ja.md)

O app grava aqui um arquivo `FunshiEngineGL_AAAAMMDD_HHMMSS.log` a cada
inicialização (cabeçalho de início + diagnóstico da GPU + mensagens `[diag]` do
render + erros). O nome leva um timestamp UTC.

- Em tempo de execução os logs são gerados na pasta `logs/` **junto ao executável**
  (com os builds típicos: `build/logs/`).
- Esta pasta do repositório fica como referência/placeholder; os `.log`
  são artefatos de execução e não são versionados.
