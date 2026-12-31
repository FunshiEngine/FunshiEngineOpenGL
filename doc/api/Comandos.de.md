# API-Referenz — Comandos

[Español](Comandos.md) · [English](Comandos.en.md) · [Português](Comandos.pt.md) · [Русский](Comandos.ru.md) · **Deutsch** · [日本語](Comandos.ja.md)

Rückgängig-/Wiederherstellen-System des Editors auf Basis des Command-Musters. `IComando` definiert die Operation, `GestorComandos` verwaltet die Verläufe, und `ComandoAgrupado` kombiniert mehrere Befehle; die Implementierungen decken Objekte, Komponenten, Transformationen, Terrain, Tilemaps und Szeneneigenschaften ab und referenzieren die Objekte per ID.

Jede Datei von `FunshiEngineGL/src/` wird mit ihren Klassen, Structs, Unions und Enums aufgeführt; unter jedem Typ listet eine Tabelle alle seine Memberfunktionen. Funktionen, die zu keinem Typ gehören (frei, auf Namespace-Ebene oder dateiintern), stehen am Ende jeder Datei.

## [`Comandos/ComandoAgrupado.h`](../../FunshiEngineGL/src/Comandos/ComandoAgrupado.h)

### `class ComandoAgrupado`

Zusammengesetzter Befehl, der mehrere `IComando` gruppiert und sie als eine einzige Operation des Verlaufs behandelt: `ejecutar` wendet sie der Reihe nach an, und `deshacer` macht sie in umgekehrter Reihenfolge rückgängig.

| Funktion | Beschreibung |
|---|---|
| `explicit ComandoAgrupado(std::string descripcion)` | Erzeugt eine leere Gruppe mit der angegebenen Beschreibung. |
| `void agregar(std::unique_ptr<IComando> comando)` | Hängt den Befehl am Ende der Gruppe an und übernimmt seinen Besitz; ignoriert Nullzeiger. |
| `bool vacio() const` | Gibt `true` zurück, wenn die Gruppe keine Befehle enthält. |
| `std::size_t cantidad() const` | Gibt die Anzahl der Befehle der Gruppe zurück. |
| `void ejecutar() override` | Führt alle Befehle der Gruppe in der Reihenfolge aus, in der sie hinzugefügt wurden. |
| `void deshacer() override` | Macht alle Befehle der Gruppe in umgekehrter Reihenfolge rückgängig. |
| `std::string descripcion() const override` | Gibt die bei der Erstellung der Gruppe angegebene Beschreibung zurück. |

## [`Comandos/Componentes/AgregarComponenteComando.h`](../../FunshiEngineGL/src/Comandos/Componentes/AgregarComponenteComando.h)

### `class AgregarComponenteComando`

Rückgängig machbarer Befehl, der über `EditorController` einem Objekt der Szene eine Komponente hinzufügt. Behält die Komponente, solange sie nicht hinzugefügt ist, und holt sie beim Rückgängigmachen zurück; identifiziert das Objekt anhand seiner ID.

| Funktion | Beschreibung |
|---|---|
| `AgregarComponenteComando(EditorController * ec,GameObject * obj,std::unique_ptr<Component> comp,SceneRegistry * sr)` | Übernimmt den Besitz der Komponente und speichert die ID und den Namen des Zielobjekts sowie den einfachen Typnamen der Komponente; fügt sie noch nicht hinzu. |
| `~AgregarComponenteComando() override = default` | Standarddestruktor; gibt die Komponente frei, wenn der Befehl sie noch besitzt. |
| `void ejecutar() override` | Sucht das Objekt per ID und fügt ihm die Komponente mittels `EditorController::addComponent` hinzu (das sie gegebenenfalls auch in der Physik registriert), wobei vermerkt wird, ob sie hinzugefügt wurde, und ihr Zeiger gespeichert wird. Tut nichts, wenn Editor, Registry, Objekt oder Komponente fehlen. |
| `void deshacer() override` | Wurde die Komponente hinzugefügt, wird sie im Objekt gefunden (per Zeiger oder, falls so nicht gefunden, per Typname) und mit `EditorController::extraerComponente` herausgelöst, wodurch ihr Besitz zurückgewonnen wird. |
| `std::string descripcion() const override` | Gibt den Text „Agregar componente: <componente> a <objeto>“ zurück. |

## [`Comandos/Componentes/AjustarPropiedadesEscenaComando.h`](../../FunshiEngineGL/src/Comandos/Componentes/AjustarPropiedadesEscenaComando.h)

### `class AjustarPropiedadesEscenaComando`

Rückgängig machbarer Befehl, der die im Inspektor bearbeiteten Szeneneigenschaften (Umgebungslicht, Nebel, Schwerkraft und 2D-Hintergrund) ändert. Speichert den vollständigen vorherigen und nachfolgenden Zustand und sucht bei jeder Anwendung die Wurzelkomponente.

| Funktion | Beschreibung |
|---|---|
| `AjustarPropiedadesEscenaComando(EditorController * editor,const funshi::escena::PropiedadesEscena & antes,const funshi::escena::PropiedadesEscena & despues)` | Speichert den Editor und Kopien der Szeneneigenschaften vor und nach der Änderung. |
| `void ejecutar() override` | Wendet die Eigenschaften nach der Änderung an. |
| `void deshacer() override` | Wendet die Eigenschaften vor der Änderung an. |
| `std::string descripcion() const override` | Gibt den lokalisierten Text der Komponente für Szeneneigenschaften zurück. |
| `void aplicar(const funshi::escena::PropiedadesEscena & datos)` | Ermittelt die Komponente `PropiedadesEscena` der Wurzel der aktuellen Editorszene und setzt darauf die angegebenen Daten; tut nichts, wenn kein Editor oder keine Komponente vorhanden ist. |

## [`Comandos/Componentes/AjustarRectUIComando.h`](../../FunshiEngineGL/src/Comandos/Componentes/AjustarRectUIComando.h)

### `class AjustarRectUIComando`

Rückgängig machbarer Befehl, der das `RectTransformUI` eines Canvas-Elements ändert, das in der Szenenansicht mit der Maus angepasst wurde. Speichert die vollständigen Werte von vorher und nachher, und das Ausführen setzt den neuen Wert erneut.

| Funktion | Beschreibung |
|---|---|
| `AjustarRectUIComando(SceneRegistry * registro,int idObjeto,const funshi::escena::RectTransformUI & antes,const funshi::escena::RectTransformUI & despues)` | Speichert das Register, die ID des Objekts und das vorherige und nachfolgende Rechteck. |
| `void ejecutar() override` | Wendet das Rechteck nach der Änderung an. |
| `void deshacer() override` | Wendet das Rechteck vor der Änderung an. |
| `std::string descripcion() const override` | Gibt „Ajustar el rectangulo de interfaz del objeto <id>“ zurück. |
| `void poner(const funshi::escena::RectTransformUI & valor)` | Sucht das Objekt anhand der id und setzt, wenn es ein `RectTransformUI` hat, die angegebenen Daten; bewirkt nichts, wenn das Register, das Objekt oder die Komponente fehlt. |

## [`Comandos/Componentes/AjustarVariableComando.h`](../../FunshiEngineGL/src/Comandos/Componentes/AjustarVariableComando.h)

### `class AjustarVariableComando`

Rückgängig machbarer Befehl, der eine Variable einer Komponente eines Objekts über einen injizierten Leser und Schreiber, die mit Text arbeiten, anpasst. Erfasst den vorherigen Wert bei der Konstruktion und protokolliert den Fehler des letzten Schreibvorgangs.

| Funktion | Beschreibung |
|---|---|
| `AjustarVariableComando(EditorController * ec,SceneRegistry * sr,int idObjeto,std::string nombreComponente,std::string nombreVariable,Lector lector,Escritor escritor,std::string valorNuevo)` | Speichert die Referenzen, Namen, Zugriffsfunktionen und den neuen Wert und liest mit dem Leser den aktuellen Wert der Variable als vorherigen Wert, sofern das Objekt (ID 0 ist die Szenenwurzel) und die Komponente existieren. |
| `~AjustarVariableComando() override = default` | Standarddestruktor. |
| `void ejecutar() override` | Schreibt den neuen Wert in die Variable. |
| `void deshacer() override` | Schreibt den bei der Erstellung des Befehls erfassten vorherigen Wert. |
| `std::string descripcion() const override` | Gibt „Ajustar <variable> de <componente> en el objeto <id>“ zurück. |
| `const std::string & valorAnterior() const` | Gibt den Wert, den die Variable vor der Anpassung hatte, als Text zurück. |
| `const std::string & ultimoError() const` | Gibt die Fehlermeldung des letzten Schreibvorgangs zurück; leer, wenn er akzeptiert wurde. |
| `void escribir(const std::string & valor)` | Löscht den letzten Fehler, sucht Objekt und Komponente nach Namen und schreibt den Wert mit dem Writer; lehnt dieser ihn ab, wird der Grund im letzten Fehler gespeichert. |

## [`Comandos/Componentes/QuitarComponenteComando.h`](../../FunshiEngineGL/src/Comandos/Componentes/QuitarComponenteComando.h)

### `class QuitarComponenteComando`

Rückgängig machbarer Befehl, der über `EditorController` eine Komponente (nach Name) von einem Objekt entfernt und die entnommene Komponente aufbewahrt, um sie beim Rückgängigmachen wieder einzufügen.

| Funktion | Beschreibung |
|---|---|
| `QuitarComponenteComando(EditorController * ec,GameObject * obj,const std::string & nombreComp,SceneRegistry * sr)` | Speichert den Editor, das Register, den Namen der Komponente sowie ID und Namen des Objekts; entfernt noch nichts. |
| `~QuitarComponenteComando() override = default` | Standarddestruktor; gibt die extrahierte Komponente frei, wenn der Befehl sie besitzt. |
| `void ejecutar() override` | Sucht die Komponente per Name im Objekt und löst sie mit `EditorController::extraerComponente` heraus, das sie auch aus der Physik abmeldet; tut nichts, wenn bereits eine herausgelöste Komponente vorhanden ist oder Daten fehlen. |
| `void deshacer() override` | Fügt die herausgelöste Komponente mittels `EditorController::addComponent` wieder in das Objekt ein. |
| `std::string descripcion() const override` | Gibt „Quitar componente: <componente> de <objeto>“ zurück. |

## [`Comandos/GestorComandos.h`](../../FunshiEngineGL/src/Comandos/GestorComandos.h)

### `class GestorComandos`

Rückgängig/Wiederholen-Verlauf des Editors auf Basis von `IComando`. Führt zwei Stapel mit einem Standardlimit von 50 Befehlen, führt Befehle aus oder registriert sie und ermöglicht es, den letzten zu entnehmen oder die ab einer Markierung gestapelten zu verwerfen.

| Funktion | Beschreibung |
|---|---|
| `GestorComandos() = default` | Standardkonstruktor: leere Verläufe und Limit von 50 Befehlen. |
| `~GestorComandos() = default` | Standarddestruktor; gibt die Befehle beider Stapel frei. |
| `void ejecutar(std::unique_ptr<IComando> comando)` | Führt den Befehl aus, legt ihn auf den Rückgängig-Verlauf (wobei der älteste verworfen wird, wenn das Limit überschritten ist) und leert den Wiederholen-Verlauf. |
| `std::string deshacer()` | Macht den letzten Befehl rückgängig und verschiebt ihn auf den Wiederholen-Stapel. Gibt seine Beschreibung zurück oder eine leere Zeichenkette, wenn nichts rückgängig zu machen war. |
| `std::string rehacer()` | Führt den zuletzt rückgängig gemachten Befehl erneut aus und verschiebt ihn auf den Rückgängig-Stapel. Gibt seine Beschreibung zurück oder eine leere Zeichenkette, wenn nichts wiederherzustellen war. |
| `void registrar(std::unique_ptr<IComando> comando)` | Legt einen Befehl, dessen Wirkung bereits angewendet ist, auf den Stapel, ohne ihn auszuführen, unter Einhaltung des Limits und unter Leerung des Wiederherstellen-Verlaufs; ignoriert Nullzeiger. |
| `const IComando * ultimo() const` | Gibt den letzten Befehl des Rückgängig-Stapels zurück oder `nullptr`, wenn er leer ist. |
| `std::unique_ptr<IComando> extraerUltimo()` | Nimmt den letzten Befehl vom Rückgängig-Stapel und gibt ihn zurück, ohne ihn rückgängig zu machen, oder `nullptr`, wenn der Stapel leer ist. |
| `bool puedeDeshacer() const` | Gibt `true` zurück, wenn Befehle zum Rückgängigmachen vorhanden sind. |
| `bool puedeRehacer() const` | Gibt `true` zurück, wenn Befehle zum Wiederherstellen vorhanden sind. |
| `size_t cantidadDeshacer() const` | Gibt die Anzahl der Befehle im Rückgängig-Stapel zurück. |
| `void limpiar()` | Leert beide Stapel des Verlaufs. |
| `void descartarHastaMarca(size_t cantidadPrevia,const IComando * ultimoPrevio)` | Kürzt den Rückgängig-Stapel auf die Größe `cantidadPrevia` (und leert den Wiederholen-Stapel), wenn der Befehl an dieser Position noch `ultimoPrevio` ist; ist die Markierung 0 oder stimmt sie nicht überein, werden beide Stapel geleert. |
| `size_t getMaxHistorial() const` | Gibt die Befehlsobergrenze des Rückgängig-Verlaufs zurück. |
| `void setMaxHistorial(size_t max)` | Setzt das Befehlslimit des Rückgängig-Verlaufs; es gilt für die nächsten Einfügungen. |

## [`Comandos/IComando.h`](../../FunshiEngineGL/src/Comandos/IComando.h)

### `class IComando`

Schnittstelle der rückgängig machbaren Operationen des Editors (Command-Muster): Jede Implementierung kann sich ausführen, rückgängig machen und beschreiben. Verwendet wird sie von `GestorComandos` und `ComandoAgrupado`.

| Funktion | Beschreibung |
|---|---|
| `virtual ~IComando() = default` | Virtueller Standarddestruktor. |
| `virtual void ejecutar() = 0` | Wendet die Wirkung des Befehls an. |
| `virtual void deshacer() = 0` | Macht die Wirkung des Befehls rückgängig. |
| `virtual std::string descripcion() const = 0` | Gibt einen lesbaren Text zurück, der den Befehl beschreibt. |

## [`Comandos/Objetos/BorrarObjetoComando.h`](../../FunshiEngineGL/src/Comandos/Objetos/BorrarObjetoComando.h)

### `class BorrarObjetoComando`

Rückgängig machbarer Befehl, der über `EditorController` ein Objekt und seinen Teilbaum löscht. Statt sie zu zerstören, bewahrt er die entnommenen Objekte auf, um sie beim Rückgängigmachen unter dem ursprünglichen Elternknoten wiederherzustellen.

| Funktion | Beschreibung |
|---|---|
| `BorrarObjetoComando(EditorController * ec,GameObject * obj,SceneRegistry * sr)` | Speichert den Editor, das Register sowie ID, Name und Eltern-ID des zu löschenden Objekts. |
| `~BorrarObjetoComando() override = default` | Standarddestruktor; gibt die vom Befehl aufbewahrten extrahierten Objekte frei. |
| `void ejecutar() override` | Sucht das Objekt per ID, aktualisiert die ID seines Elternobjekts und löst seinen Teilbaum mit `EditorController::extraerSubarbol` heraus (das Physikkörper abmeldet und die Auswahl leert), wobei er zum Rückgängigmachen gespeichert wird. |
| `void deshacer() override` | Stellt den herausgelösten Teilbaum unter dem ursprünglichen Elternobjekt (per ID gesucht) mittels `EditorController::restaurarSubarbol` wieder her. |
| `std::string descripcion() const override` | Gibt „Borrar objeto: <nombre>“ zurück. |

## [`Comandos/Objetos/CrearObjetoComando.h`](../../FunshiEngineGL/src/Comandos/Objetos/CrearObjetoComando.h)

### `class CrearObjetoComando`

Rückgängig machbarer Befehl, der ein bereits von einer Fabrik erzeugtes Objekt in die Szene einfügt. Speichert den Elternknoten nach ID und löst ihn bei jeder Ausführung auf; beim Rückgängigmachen entnimmt er den erzeugten Teilbaum und bewahrt ihn für das Wiederholen auf.

| Funktion | Beschreibung |
|---|---|
| `GameObject * resolverPadre() const` | Gibt das per ID gesuchte Elternobjekt zurück oder die Wurzel der Szene, wenn es nicht existiert; `nullptr`, wenn keine Registry vorhanden ist. |
| `CrearObjetoComando(EditorController * ec,SceneRegistry * sr,std::unique_ptr<GameObject> o,GameObject * p=nullptr)` | Übernimmt den Besitz des Objekts und speichert die ID des Elternknotens (0, die Wurzel, falls nicht angegeben) und den Namen des Objekts oder, falls es keinen hat, den Namen seines Typs. |
| `~CrearObjetoComando() override = default` | Standarddestruktor; gibt das vom Befehl aufbewahrte Objekt oder den Teilbaum frei. |
| `void ejecutar() override` | Beim ersten Mal wird das Objekt mit `EditorController::createGameObject` unter dem aufgelösten Elternobjekt eingefügt; beim Wiederholen wird der gespeicherte Teilbaum wiederhergestellt. In beiden Fällen wird die ID des erstellten Objekts registriert. |
| `void deshacer() override` | Löst den Teilbaum des erstellten Objekts aus der Szene, speichert ihn zum Wiederholen und setzt die erstellte ID auf -1. |
| `std::string descripcion() const override` | Gibt „Crear objeto: <nombre>“ zurück. |
| `int idCreado() const` | Gibt die id des bei der letzten Ausführung erstellten Objekts zurück oder -1, wenn noch nicht ausgeführt oder rückgängig gemacht wurde. |

## [`Comandos/Objetos/DuplicarObjetoComando.h`](../../FunshiEngineGL/src/Comandos/Objetos/DuplicarObjetoComando.h)

### `class DuplicarObjetoComando`

Rückgängig machbarer Befehl, der ein Objekt mit seinem Teilbaum über `EditorController` dupliziert, der die geklonten Körper registriert und die Ereignisse veröffentlicht. Speichert nur IDs: Rückgängigmachen löscht die Kopien, und Wiederholen dupliziert das Original erneut.

| Funktion | Beschreibung |
|---|---|
| `DuplicarObjetoComando(EditorController * ec,GameObject * obj,GameObject * padre,SceneRegistry * sr)` | Speichert den Editor, das Register, ID und Namen des Originalobjekts und die Eltern-ID der Kopie. |
| `~DuplicarObjetoComando() override = default` | Standarddestruktor. |
| `void ejecutar() override` | Dupliziert das Original mit `EditorController::duplicarObjeto` unter dem angegebenen Elternobjekt und durchläuft die Kopie rekursiv, um die IDs aller erstellten Objekte zu registrieren. |
| `void deshacer() override` | Löscht mit `EditorController::deleteGameObject` in umgekehrter Reihenfolge die erstellten Objekte, die noch existieren, und leert die ID-Liste. |
| `std::string descripcion() const override` | Gibt „Duplicar objeto: <nombre>“ zurück. |

## [`Comandos/Objetos/EstablecerTagComando.h`](../../FunshiEngineGL/src/Comandos/Objetos/EstablecerTagComando.h)

### `class EstablecerTagComando`

Rückgängig machbarer Befehl, der die Markierung (Tag) eines Objekts setzt und beim Rückgängigmachen die vorherige wiederherstellt.

| Funktion | Beschreibung |
|---|---|
| `EstablecerTagComando(EditorController * ec,SceneRegistry * sr,GameObject * obj,std::string nuevaEtiqueta)` | Speichert das neue Tag und vom Objekt dessen ID, Namen und aktuelles Tag. |
| `~EstablecerTagComando() override = default` | Standarddestruktor. |
| `void ejecutar() override` | Sucht das Objekt per ID und weist ihm das neue Tag zu. |
| `void deshacer() override` | Sucht das Objekt per ID und stellt sein vorheriges Tag wieder her. |
| `std::string descripcion() const override` | Gibt „Etiquetar <objeto> como <etiqueta>“ zurück. |

## [`Comandos/Objetos/LimpiarEscenaComando.h`](../../FunshiEngineGL/src/Comandos/Objetos/LimpiarEscenaComando.h)

### `class LimpiarEscenaComando`

Rückgängig machbarer Befehl, der die Szene leert, indem er jeden direkten Kindteilbaum der Wurzel entnimmt, mit Ausnahme desjenigen, der die erste Spielkamera enthält. Speichert die Teilbäume der Reihe nach sowie die Position der Kamera, um die Hierarchie beim Rückgängigmachen unverändert wiederherzustellen.

| Funktion | Beschreibung |
|---|---|
| `LimpiarEscenaComando(EditorController * ec,SceneRegistry * sr)` | Speichert den Editor und das Register; entnimmt noch nichts. |
| `~LimpiarEscenaComando() override = default` | Standarddestruktor; gibt die vom Befehl aufbewahrten extrahierten Teilbäume frei. |
| `void ejecutar() override` | Ermittelt das direkte Kind der Wurzel, das das erste Objekt mit `CameraComponent` enthält, behält es bei und vermerkt seine Position; löst mit `EditorController::extraerSubarbol` alle übrigen direkten Kinder der Wurzel heraus und speichert ihre Teilbäume der Reihe nach. |
| `void deshacer() override` | Löst vorübergehend den beibehaltenen Teilbaum der Kamera heraus und stellt unter der Wurzel alle gespeicherten Teilbäume wieder her, wobei der der Kamera an seiner ursprünglichen Position wieder eingefügt wird. |
| `std::string descripcion() const override` | Gibt den lokalisierten Text der Aktion zum Leeren der Szene zurück. |

## [`Comandos/Objetos/ReparentarComando.h`](../../FunshiEngineGL/src/Comandos/Objetos/ReparentarComando.h)

### `class ReparentarComando`

Rückgängig machbarer Befehl, der über `EditorController::reparentGameObject` den Elternknoten eines Objekts in der Hierarchie ändert und dabei die IDs des vorherigen und des neuen Elternknotens speichert.

| Funktion | Beschreibung |
|---|---|
| `ReparentarComando(EditorController * ec,GameObject * obj,GameObject * nuevoPadre,SceneRegistry * sr)` | Speichert ID und Namen des Objekts, die ID seines aktuellen Elternknotens und die ID des neuen Elternknotens. |
| `~ReparentarComando() override = default` | Standarddestruktor. |
| `void ejecutar() override` | Sucht das Objekt und das neue Elternobjekt per ID und verschiebt das Objekt mit `EditorController::reparentGameObject` darunter, das den Physikkörper unter Beibehaltung der Pose aktualisiert; tut nichts, wenn eines davon nicht existiert. |
| `void deshacer() override` | Sucht das Objekt und das vorherige Elternobjekt per ID und platziert es wieder unter diesem Elternobjekt; tut nichts, wenn eines davon nicht existiert. |
| `std::string descripcion() const override` | Gibt „Reparentar: <nombre>“ zurück. |

## [`Comandos/Terreno/CapasTerrenoComando.h`](../../FunshiEngineGL/src/Comandos/Terreno/CapasTerrenoComando.h)

### `class CapasTerrenoComando`

Rückgängig machbarer Befehl, der das Hinzufügen oder Entfernen einer Malschicht eines `Terreno` im Verlauf festhält. Speichert den vorherigen und nachfolgenden `EstadoCapasTerreno`; wird mit bereits angewendeter Änderung erzeugt, weshalb seine erste Ausführung nichts tut.

| Funktion | Beschreibung |
|---|---|
| `CapasTerrenoComando(SceneRegistry * escena,int idObjeto,EstadoCapasTerreno antes,EstadoCapasTerreno despues,std::string descripcion)` | Speichert das Register, die ID des Objekts, den vorherigen und nachfolgenden Schichtzustand sowie die Beschreibung und markiert die Änderung als bereits angewendet. |
| `void ejecutar() override` | Beim ersten Mal wird nur die Markierung der bereits angewendeten Änderung entfernt; bei den folgenden Malen (Wiederholen) wird im `Terreno` der Ebenenzustand nach der Änderung wiederhergestellt. |
| `void deshacer() override` | Stellt im `Terreno` den vorherigen Ebenenzustand wieder her. |
| `std::string descripcion() const override` | Gibt die bei der Erstellung des Befehls erhaltene Beschreibung zurück. |
| `Terreno * terreno() const` | Gibt die Komponente `Terreno` des per ID gesuchten Objekts zurück oder `nullptr`, wenn das Objekt oder die Komponente nicht existieren. |

## [`Comandos/Terreno/PincelTerrenoComando.h`](../../FunshiEngineGL/src/Comandos/Terreno/PincelTerrenoComando.h)

### `class PincelTerrenoComando`

Rückgängig machbarer Befehl, der einen vollständigen Pinselstrich auf einem `Terreno` als `ParcheTerreno` darstellt. Der Strich wurde bereits beim Malen angewendet: Die erste Ausführung tut nichts, Wiederholen schreibt den nachfolgenden Zustand und Rückgängigmachen den vorherigen.

| Funktion | Beschreibung |
|---|---|
| `PincelTerrenoComando(SceneRegistry * escena,int idObjeto,ParcheTerreno parche)` | Speichert das Register, die ID des Objekts und den `ParcheTerreno` des Strichs und markiert den Strich als bereits angewendet. |
| `void ejecutar() override` | Beim ersten Mal wird nur die Markierung des bereits angewendeten Strichs entfernt; bei den folgenden Malen wird der `ParcheTerreno` mit dem Zustand nach dem Strich angewendet. |
| `void deshacer() override` | Wendet den `ParcheTerreno` mit dem Zustand vor dem Strich an. |
| `std::string descripcion() const override` | Gibt „Pincel de terreno (<n> KB)“ mit der Größe des `ParcheTerreno` in Kilobyte zurück. |
| `class:Terreno * terreno() const` | Gibt die Komponente `Terreno` des per ID gesuchten Objekts zurück oder `nullptr`, wenn sie nicht existiert. |

## [`Comandos/Terreno/ResolucionTerrenoComando.h`](../../FunshiEngineGL/src/Comandos/Terreno/ResolucionTerrenoComando.h)

### `class ResolucionTerrenoComando`

Rückgängig machbarer Befehl, der die Änderung der Vertexanzahl eines `Terreno` festhält und dabei die vollständigen Terraindaten vor und nach dem Resampling speichert. Wird mit bereits angewendeter Änderung erzeugt, weshalb seine erste Ausführung nichts tut.

| Funktion | Beschreibung |
|---|---|
| `ResolucionTerrenoComando(SceneRegistry * escena,int idObjeto,Datos antes,Datos despues,std::string descripcion)` | Speichert das Register, die ID des Objekts, die vorherigen und nachfolgenden Terraindaten (gemeinsam genutzt) und die Beschreibung und markiert die Änderung als bereits angewendet. |
| `void ejecutar() override` | Beim ersten Mal wird nur die Markierung der bereits angewendeten Änderung entfernt; bei den folgenden Malen werden im `Terreno` die Daten nach der Änderung wiederhergestellt. |
| `void deshacer() override` | Stellt im `Terreno` die Daten vor der Auflösungsänderung wieder her. |
| `std::string descripcion() const override` | Gibt die bei der Erstellung des Befehls erhaltene Beschreibung zurück. |
| `Terreno * terreno() const` | Gibt die Komponente `Terreno` des per ID gesuchten Objekts zurück oder `nullptr`, wenn sie nicht existiert. |

## [`Comandos/Tilemap/PintarTilesComando.h`](../../FunshiEngineGL/src/Comandos/Tilemap/PintarTilesComando.h)

### `class PintarTilesComando`

Rückgängig machbarer Befehl, der einen Tile-Malstrich als Liste der geänderten Zellen (`CambioTile`) einer `Tilemap` darstellt. Das Ausführen wendet die neuen Werte erneut an, und das Rückgängigmachen setzt jede Zelle auf ihren vorherigen Wert zurück.

| Funktion | Beschreibung |
|---|---|
| `PintarTilesComando(SceneRegistry * escena,int idObjeto,std::vector<CambioTile> cambios)` | Speichert das Register, die ID des Objekts und die Liste der Zelländerungen. |
| `void ejecutar() override` | Wendet die neuen Werte jeder Zelle mit `PincelTilemap::rehacer` erneut auf die `Tilemap` an. |
| `void deshacer() override` | Setzt jede Zelle der `Tilemap` mit `PincelTilemap::deshacer` auf ihren vorherigen Wert zurück. |
| `std::string descripcion() const override` | Gibt „Pintar tiles (<n> celdas)“ mit der Anzahl der Änderungen zurück. |
| `class:Tilemap * tilemap() const` | Gibt die Komponente `Tilemap` des per ID gesuchten Objekts zurück oder `nullptr`, wenn sie nicht existiert. |

## [`Comandos/Transform/TransformComando.h`](../../FunshiEngineGL/src/Comandos/Transform/TransformComando.h)

### `class TransformComando`

Rückgängig machbarer Befehl, der Position, Rotation (Winkel und Achse) und Skalierung des `Transform` eines Objekts ändert. Erfasst den vorherigen Zustand bei der Konstruktion und erhält den neuen mit `setNuevoEstado`.

| Funktion | Beschreibung |
|---|---|
| `TransformComando(EditorController * ec,GameObject * obj,SceneRegistry * sr)` | Speichert ID und Namen des Objekts und kopiert die aktuelle Translation, Rotation und Skalierung seines `Transform` als vorherigen Zustand. |
| `~TransformComando() override = default` | Standarddestruktor. |
| `void setNuevoEstado(float px,float py,float pz,float angle,float rx,float ry,float rz,float sx,float sy,float sz)` | Speichert die neue Position, den neuen Rotationswinkel und die neue Rotationsachse sowie die neue Skalierung und markiert den neuen Zustand als verfügbar. |
| `void ejecutar() override` | Wendet die neue Position, Rotation und Skalierung auf das `Transform` des Objekts an; tut nichts, wenn `setNuevoEstado` nicht aufgerufen wurde oder das Objekt nicht existiert. |
| `void deshacer() override` | Stellt im `Transform` des Objekts die vorherige Position, Rotation und Skalierung wieder her. |
| `std::string descripcion() const override` | Gibt „Transformar: <nombre>“ zurück. |
