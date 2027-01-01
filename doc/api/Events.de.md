# API-Referenz — Events

[Español](Events.md) · [English](Events.en.md) · [Português](Events.pt.md) · [Русский](Events.ru.md) · **Deutsch** · [日本語](Events.ja.md)

Publish/Subscribe-Ereignisbusse der Engine. `EventBus` verbreitet Szenenereignisse (Erstellung, Löschung, Umhängen und Auswahl von Objekten, Komponentenänderungen), die über Laufzeit-Handles identifiziert werden, und `EditorEventBus` verbreitet Ereignisse zwischen GUI-Fenstern des Editors, ohne dass diese einander kennen. Beide stellen jedes Ereignis synchron an eine Kopie der aktiven Abonnenten zu und begrenzen die Reentranz auf eine maximale Tiefe.

Jede Datei von `FunshiEngineGL/src/` wird mit ihren Klassen, Structs, Unions und Enums aufgeführt; unter jedem Typ listet eine Tabelle alle seine Memberfunktionen. Funktionen, die zu keinem Typ gehören (frei, auf Namespace-Ebene oder dateiintern), stehen am Ende jeder Datei.

## [`Events/EditorEventBus.h`](../../FunshiEngineGL/src/Events/EditorEventBus.h)

### `enum EditorEventType`

Typ eines `EditorEvent`: gibt an, was sich in der Editor-GUI geändert hat, zum Beispiel die Sichtbarkeit von Fenstern (`VentanaEstadoCambio`), das Erscheinungsbild, die aktive Kamera, die Sprache, die Maus- und Bewegungsempfindlichkeit, die Lautstärke, die Oberflächenskalierung, Tastenkürzel, verschobene oder umbenannte Dateien (`ArchivosReubicados`), das Zurücksetzen der Konfiguration und das Öffnen von Dateien im Text-, Animations- oder Sprite-Editor.

### `struct EditorEvent`

Nachricht, die über `EditorEventBus` läuft. Enthält den `EditorEventType` und einen Satz von Nutzlastfeldern (Name und Sichtbarkeit eines Fensters, Sprache, Skalierung, Pfad, Empfindlichkeiten, Lautstärke, Kamera- und Objekt-Handles, `Apariencia`-Profil, Tastenkürzelzuordnung und -profile, alter und neuer Pfad); jeder Typ verwendet nur die ihm zugehörigen Felder, der Rest behält seinen Standardwert.

### `class EditorEventBus`

Publish/Subscribe-Bus der Editor-GUI für `EditorEvent`. Die Fenster abonnieren mit einem Callback und erhalten ein Token zum Abmelden; `publish` stellt das Ereignis synchron an die aktiven Abonnenten zu und verwirft verschachtelte Ausgaben jenseits von `kMaxProfundidadEmision` (16). Sein Besitzer ist `GUIManager`.

| Funktion | Beschreibung |
|---|---|
| `EditorEventBus() = default` | Standardkonstruktor: Bus ohne Abonnenten und mit dem nächsten Token auf 1. |
| `~EditorEventBus() = default` | Standarddestruktor. |
| `EditorEventBus(const EditorEventBus &) = delete` | Gelöschter Kopierkonstruktor: `EditorEventBus` kann nicht kopiert werden. |
| `EditorEventBus & operator =(const EditorEventBus &) = delete` | Gelöschter Kopierzuweisungsoperator: `EditorEventBus` kann nicht kopiert werden. |
| `std::size_t subscribe(Callback callback)` | Registriert `callback` als aktiven Abonnenten und gibt ein eindeutiges, steigendes Token zur Verwendung mit `unsubscribe` zurück. |
| `void unsubscribe(std::size_t token)` | Markiert das Abonnement des `token` als inaktiv und entfernt es aus der Registry; existiert das Token nicht, geschieht nichts. Ein während einer Emission abgemeldetes Abonnement erhält das gerade emittierte Ereignis nicht. |
| `void publish(const EditorEvent & event)` | Liefert `event` synchron an alle aktiven Abonnenten aus, wobei eine Kopie der Liste durchlaufen wird, um An- und Abmeldungen aus den Callbacks zu tolerieren. Erreicht die Tiefe verschachtelter Sendungen `kMaxProfundidadEmision`, wird das Ereignis verworfen. |

### `struct EditorEventBus::Entrada`

Interner Eintrag eines Abonnements von `EditorEventBus`: der Callback und ein Flag `activa`, das beim Abmelden ausgeschaltet wird.

## [`Events/EditorEventBus.cpp`](../../FunshiEngineGL/src/Events/EditorEventBus.cpp)

### `struct (anonym)::GuardProfundidadEditor`

Interner RAII-Guard von `EditorEventBus::publish`, der den Zähler der Ausgabetiefe bei der Konstruktion erhöht und bei der Zerstörung verringert.

| Funktion | Beschreibung |
|---|---|
| `explicit GuardProfundidadEditor(int & c)` | Speichert die Referenz auf den Tiefenzähler und erhöht seinen Wert. |
| `~GuardProfundidadEditor()` | Verringert den referenzierten Tiefenzähler. |

## [`Events/EventBus.h`](../../FunshiEngineGL/src/Events/EventBus.h)

### `enum SceneEventType`

Typ eines `SceneEvent`: `ObjectCreated`, `ObjectDeleted`, `ObjectReparented`, `ComponentChanged`, `SceneCleared`, `ObjectSelected` und `ComponentStructureChanged`.

### `struct SceneEvent`

In `EventBus` veröffentlichtes Szenenereignis. Identifiziert das betroffene Objekt und ein verwandtes Objekt über Laufzeit-`ObjetoHandle` ohne rohe Zeiger und enthält eine Kopie der persistenten ID des Objekts (`objectId`, -1, falls nicht zutreffend).

### `class EventBus`

Publish/Subscribe-Bus für Szenenereignisse (`SceneEvent`). Abonnenten registrieren sich mit einem Callback und erhalten ein Token zum Abmelden; `publish` stellt das Ereignis synchron an die aktiven Abonnenten zu und verwirft verschachtelte Ausgaben jenseits von `kMaxProfundidadEmision` (16).

| Funktion | Beschreibung |
|---|---|
| `EventBus() = default` | Standardkonstruktor: Bus ohne Abonnenten und mit dem nächsten Token auf 1. |
| `~EventBus() = default` | Standarddestruktor. |
| `EventBus(const EventBus &) = delete` | Gelöschter Kopierkonstruktor: `EventBus` kann nicht kopiert werden. |
| `EventBus & operator =(const EventBus &) = delete` | Gelöschter Kopierzuweisungsoperator: `EventBus` kann nicht kopiert werden. |
| `std::size_t subscribe(Callback callback)` | Registriert `callback` als aktiven Abonnenten und gibt ein eindeutiges, steigendes Token zur Verwendung mit `unsubscribe` zurück. |
| `void unsubscribe(std::size_t token)` | Markiert das Abonnement des `token` als inaktiv und entfernt es aus der Registry; existiert das Token nicht, geschieht nichts. Ein während einer Emission abgemeldetes Abonnement erhält das gerade emittierte Ereignis nicht. |
| `void publish(const SceneEvent & event)` | Liefert `event` synchron an alle aktiven Abonnenten aus, wobei eine Kopie der Liste durchlaufen wird, um An- und Abmeldungen aus den Callbacks zu tolerieren. Erreicht die Tiefe verschachtelter Sendungen `kMaxProfundidadEmision`, wird das Ereignis verworfen. |

### `struct EventBus::Entrada`

Interner Eintrag eines Abonnements von `EventBus`: der Callback und ein Flag `activa`, das beim Abmelden ausgeschaltet wird.

## [`Events/EventBus.cpp`](../../FunshiEngineGL/src/Events/EventBus.cpp)

### `struct (anonym)::GuardProfundidad`

Interner RAII-Guard von `EventBus::publish`, der den Zähler der Ausgabetiefe bei der Konstruktion erhöht und bei der Zerstörung verringert.

| Funktion | Beschreibung |
|---|---|
| `explicit GuardProfundidad(int & c)` | Speichert die Referenz auf den Tiefenzähler und erhöht seinen Wert. |
| `~GuardProfundidad()` | Verringert den referenzierten Tiefenzähler. |
