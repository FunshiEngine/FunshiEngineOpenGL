# Logs

[Español](README.md) · [English](README.en.md) · [Português](README.pt.md) · [Русский](README.ru.md) · **Deutsch** · [日本語](README.ja.md)

Die App schreibt hier bei jedem Start eine Datei `FunshiEngineGL_JJJJMMTT_HHMMSS.log`
(Start-Header + GPU-Diagnose + `[diag]`-Meldungen des Renderers +
Fehler). Der Name enthält einen UTC-Zeitstempel.

- Zur Laufzeit entstehen die Logs im Ordner `logs/` **neben der ausführbaren Datei**
  (bei den üblichen Builds: `build/logs/`).
- Dieser Ordner im Repository dient als Referenz/Platzhalter; die `.log`-Dateien
  sind Laufzeitartefakte und werden nicht versioniert.
