# API Reference — GUI

[Español](GUI.md) · **English** · [Português](GUI.pt.md) · [Русский](GUI.ru.md) · [Deutsch](GUI.de.md) · [日本語](GUI.ja.md)

Base of the editor's ImGui windows and centralized registry of their names. `GeneralUserInterface` defines the open, draw contents and close cycle implemented by the panels, and `WindowNames` provides the internal identifiers and translated titles shared by the dock and the panels.

Each file of `FunshiEngineGL/src/` is listed with its classes, structs, unions and enums; under each type, a table lists all of its member functions. Functions that do not belong to a type (free, namespace-level or file-internal) are listed at the end of each file.

## Files at the root of `GUI/`

### [`GUI/GeneralUserInterface.h`](../../FunshiEngineGL/src/GUI/GeneralUserInterface.h)

#### `class GeneralUserInterface`

Abstract base class of the editor's ImGui windows. Stores the internal name, the visibility state and the window flags; `initGUI()` and `endGUI()` open and close the window, and each derived panel implements `contentGUI()` and `printGUI()`.

| Function | Description |
|---|---|
| `GeneralUserInterface(string nameGUI,bool stateGUI,ImGuiWindowFlags flagGUI)` | Constructs the window with its internal name, its initial visibility state and its ImGui flags. |
| `virtual ~GeneralUserInterface() = default` | Default virtual destructor. |
| `void setNameGui(string nameGUI)` | Replaces the window's internal name. |
| `void setStateGui(bool stateGUI)` | Changes the window's visibility state (open or closed). |
| `const string & getNameGui() const` | Returns a constant reference to the window's internal name. |
| `bool getStateGui() const` | Returns the visibility state of the window. |
| `ImGuiWindowFlags getFlagGui() const` | Returns the window's ImGui flags. |
| `virtual void initGUI()` | Opens the window with `ImGui::Begin` using the translated title from `WindowNames::titulo`, the visibility state (which ImGui can set to `false` when closing it) and the flags. |
| `virtual void contentGUI() = 0` | Pure virtual method: draws the panel content inside the open window. |
| `virtual void printGUI() = 0` | Pure virtual method: draws the panel's whole window in the current frame. |
| `virtual void endGUI()` | Closes the window with `ImGui::End`. |

### [`GUI/RutasAbiertas.h`](../../FunshiEngineGL/src/GUI/RutasAbiertas.h)

#### `class RutasAbiertas::FormaCacheada`

Canonical form of the path open in a workspace: it is computed once and reused while the path stays the same.

| Function | Description |
|---|---|
| `const std::filesystem::path & de(const std::string & ruta)` | Returns the canonical form of `ruta`; it computes it only the first time or when `ruta` differs from the previous one. |

#### `class RutasAbiertas::Consulta`

Compares a path with one or more open paths using the same rule as `coinciden`: the canonical form of the queried path is computed at most once and that of each open path comes from its `FormaCacheada`.

| Function | Description |
|---|---|
| `explicit Consulta(const std::string & ruta)` | Prepares the query for `ruta`, which must stay alive while the query is used. |
| `bool coincide(const std::string & abierta,FormaCacheada & formaAbierta)` | Returns `true` if the queried path and `abierta` name the same file (equal as text or with the same canonical form); `false` if `abierta` is empty. |

#### Free and internal functions

| Function | Description |
|---|---|
| `std::filesystem::path formaCanonica(const std::string & ruta)` | Returns the canonical form of `ruta` using `weakly_canonical` (resolves `.`, `..` and the symbolic links of the part that exists), or an empty path if it fails. |
| `bool coinciden(const std::string & ruta,const std::string & abierta)` | Returns `true` if `ruta` and `abierta` name the same file: they are equal as text or have the same canonical form, also through symbolic links. An empty open path matches nothing. |
| `bool coinciden(const std::string & ruta,const std::filesystem::path & formaRuta,const std::string & abierta,FormaCacheada & formaAbierta)` | Same as the previous one, with the canonical form of `ruta` already computed in `formaRuta` and that of `abierta` taken from `formaAbierta`. |
| `void calcularFormas(const std::vector<std::string> & rutas,std::vector<std::filesystem::path> & formas)` | Replaces the contents of `formas` with the canonical form of each path in `rutas`, in the same order. |
| `std::size_t formasCalculadas() noexcept` | Returns how many canonical forms have been computed since the process started. |

### [`GUI/WindowNames.h`](../../FunshiEngineGL/src/GUI/WindowNames.h)

#### Free and internal functions

| Function | Description |
|---|---|
| `std::string titulo(const std::string & nombre)` | Returns the title for `ImGui::Begin` in the format `<nombre traducido>###<nombre>`, so that the ImGui ID depends only on the internal name; if the window has no translatable title it returns the name as is. |
| `const char * nombreVisible(const std::string & nombre)` | Returns the visible name of the window in the current language, or `nullptr` if it has no translatable title. |
| `std::string idImGui(const std::string & nombre)` | Returns the name with which ImGui looks up or docks the window: `###<nombre>` if it has a translatable title, or the name as is. |
| `std::string parteId(const char * nombreImGui)` | Returns the ID part of an ImGui window name: what follows `###`, or the whole name if it does not contain that sequence. |

### [`GUI/WindowNames.cpp`](../../FunshiEngineGL/src/GUI/WindowNames.cpp)

#### `struct WindowNames::(anonymous)::TituloVentana`

Pair of the internal titles table: internal name of an editor window and the `Localizacion::Texto` key of its translatable title.

#### Free and internal functions

| Function | Description |
|---|---|
| `const TituloVentana * buscar(const std::string & nombre)` | Linearly searches for the name in the table of translatable titles and returns its entry, or `nullptr` if the window has no translatable title. |

## GUI/DockSpaceGUI

The editor's ImGui-based root docking window (DockSpace). Builds the initial panel layout, keeps the docked windows inside the space and saves and restores the active tabs and focus when switching workspaces.

### [`GUI/DockSpaceGUI/DockSpaceInterface.h`](../../FunshiEngineGL/src/GUI/DockSpaceGUI/DockSpaceInterface.h)

#### `class DockSpaceInterface`

ImGui interface that creates the DockSpace covering the main viewport and lays out the editor panels in it (object tree, scenes, files, settings, scene view, folder, terminal and camera list). Remembers the last valid node of each window to re-dock those left floating, and saves the selected tabs per node to restore them.

| Function | Description |
|---|---|
| `DockSpaceInterface(bool stateGUI)` | Constructs the interface with the name `WindowNames::EditorDockSpace`, the visibility state `stateGUI` and the `ImGuiWindowFlags_NoDocking` flag. |
| `void initGUI() override` | Gets the DockSpace ID and, if the node does not exist yet, creates the initial layout: splits the space into a left column (divided in two), right column, bottom strip and central node, docks each panel in its node and records those nodes as the last valid destination of each window. |
| `void contentGUI() override` | Draws the DockSpace over the main viewport with a transparent central node (`PassthruCentralNode`) and the node flags from `Widgets`, applying the editor's tab style around the call. |
| `void endGUI() override` | Empty implementation: the DockSpace does not require an explicit close. |
| `void printGUI() override` | Runs `initGUI`, `contentGUI` and `endGUI` in order. |
| `void repararVentanasFlotantes()` | Iterates over the known panels and the preview windows; those still docked in a DockSpace leaf update their last valid node, and those left floating are redocked into that last node or, if it no longer exists, into the central node or the first leaf. Does not move windows while they are being dragged with the left mouse button. |
| `void capturarEstadoTabs()` | Saves the selected tab of each leaf that belongs to the DockSpace and the ID of the window with navigation focus, unless it is a popup or a modal. |
| `void solicitarRestaurarEstadoTabs()` | Schedules tab restoration during the next two frames if there are saved tabs or focus. |
| `void cancelarRestauracionTabs()` | Cancels the scheduled tab restore. |
| `bool restauracionTabsPendiente() const` | Indicates whether there are frames left pending for tab restoration. |
| `void aplicarRestauracionTabsSiPendiente()` | If a restore is scheduled and no modal is visible, reselects in each node the saved tab that is still present, returns focus to the saved window if it was active, and decrements one restore frame. |

## GUI/EditorTexto

Text and code editor integrated into the engine's editor. `DocumentoTexto` reads and saves files atomically and detects changes on disk, and `EditorTextoInterface` presents a tabbed window with per-language syntax highlighting, search and confirmation when closing documents with unsaved changes.

### [`GUI/EditorTexto/DocumentoTexto.h`](../../FunshiEngineGL/src/GUI/EditorTexto/DocumentoTexto.h)

#### `class DocumentoTexto`

Text document open in the engine editor: stores the path, the last content read or saved, and the file's modification date. Decides which extensions are edited in the engine and which language they correspond to, and saves atomically; each tab of `EditorTextoInterface` contains one.

| Function | Description |
|---|---|
| `static bool esEditable(const std::string & ruta)` | Returns `true` if the file's extension is in the list of formats opened in the engine's editor (text, C/C++, Java, Rust, Kotlin, web, GLSL, Lua, JSON, YAML, INI, `.fnep`, `.log`, among others). |
| `static Lenguaje lenguajeDe(const std::string & ruta)` | Returns the `Lenguaje` that corresponds to the file's extension; unrecognized extensions give `Texto`. |
| `bool abrir(const std::string & ruta,std::string & error)` | Reads the whole file in binary mode and stores it as the saved content, together with the path and its modification date. Returns `false` and leaves the path in `error` if it cannot be opened. |
| `bool guardar(const std::string & texto,std::string & error)` | Writes `texto` to a `.tmp` file and renames it over the file; if it succeeds it updates the saved content and the date. Returns `false` and leaves the path in `error` if the write or the rename fails. |
| `bool estaSucio(const std::string & textoActual) const` | Returns `true` if `textoActual` differs from the last saved content. |
| `bool cambioEnDisco() const` | Returns `true` if the file's modification date on disk differs from the one recorded when opening or saving. |
| `const std::string & ruta() const` | Returns the document's path. |
| `const std::string & textoGuardado() const` | Returns the last content read or saved. |
| `std::string nombre() const` | Returns the document's file name, without the folder. |
| `static std::string extension(const std::string & ruta)` | Returns the file's extension in lowercase, with the dot. |
| `void recordarFecha()` | Records the current modification date of the file on disk. |

#### `enum DocumentoTexto::Lenguaje`

Language associated with a document according to its extension: `Texto`, `Cpp` (also Java, JavaScript, Rust and Kotlin), `C`, `Glsl` or `Lua`.

### [`GUI/EditorTexto/EditorTextoInterface.h`](../../FunshiEngineGL/src/GUI/EditorTexto/EditorTextoInterface.h)

#### `class EditorTextoInterface`

Engine text editor window, derived from `GeneralUserInterface`. Handles several document tabs with syntax highlighting through `TextEditor`, saving with Ctrl+S, search with Ctrl+F, detection of external changes on disk, and confirmation when closing documents with unsaved changes.

| Function | Description |
|---|---|
| `EditorTextoInterface()` | Constructor: registers the window with the name `WindowNames::EditorTexto`, initially closed and without taking focus when it appears. |
| `void abrir(const std::string & ruta)` | Opens the file in a new tab, or focuses the existing one if it was already open, and brings the window to the front. Configures the highlighting according to the extension, a tab width of 4 and the content read; if it cannot open it, it shows an error message. |
| `void cerrarTodas()` | Closes all tabs without saving and resets the internal focus, message and search state. |
| `void solicitarFoco()` | Requests that the window be brought to the front on the next frame. |
| `bool focoSolicitado() const` | Returns `true` if bringing the window to the front was requested. |
| `std::size_t cantidadAbiertos() const` | Returns the number of open tabs. |
| `bool estaAbierto(const std::string & ruta) const` | Returns `true` if the window is visible and the file is open in any tab, comparing normalized paths. |
| `bool esArchivoActivo(const std::string & ruta) const` | Returns `true` if the window is visible and the file is that of the active tab. |
| `std::string rutaActiva() const` | Returns the path of the active tab's document, or an empty string if the window is hidden or there is no active tab. |
| `void contentGUI() override` | Draws the window content: checks for changes on disk, toolbar, reorderable tabs with an unsaved-changes mark, external change notice with options to reload or ignore, code area with a monospaced font and a context menu to copy, cut, paste and select all text, status bar and close modal. Handles Ctrl+S and Ctrl+F when the window has focus. |
| `void printGUI() override` | Draws the window with an initial size of 760 × 520 scaled pixels, brings it to the front if requested and calls `contentGUI` when it is visible. |
| `void guardar(Pestana & pestana)` | Saves the tab's text to disk; if it succeeds it clears the change and external change marks and shows a save notice, and if it fails it shows an error message. |
| `void recargar(Pestana & pestana)` | Rereads the tab's file and replaces the editor's text, discarding unsaved changes; always clears the external change mark. |
| `void cerrar(std::size_t indice)` | Closes the tab at the given index and adjusts the active index if it ends up out of range. |
| `void revisarDisco()` | At most once per second checks whether the open files changed on disk: reloads those without unsaved changes and flags with a warning those that have them. |
| `void aplicarPaletaTema(TextEditor & editor) const` | Applies the dark or light palette to the editor according to the brightness of the text color of the current ImGui style. |
| `void dibujarBarraHerramientas()` | Draws the toolbar with the Save (highlighted if there are changes), Reload, Undo, Redo and Find buttons, and on the right an unsaved-changes indicator or the last message. |
| `void dibujarBarraBusqueda(Pestana & pestana)` | Draws the search bar if it is active: text field (Enter searches, Shift+Enter backward), Previous and Next buttons, match count and a button or Escape to close it. |
| `void dibujarBarraEstado(const Pestana & pestana)` | Draws the bottom status bar with the short path (context menu to copy the full path) and, on the right, the cursor line and column, line count, encoding and language. |
| `void dibujarEstadoVacio()` | Draws a centered card with the editor's title and the notice that there are no open files. |
| `void dibujarModalCerrar()` | If there is a tab with changes requesting to close, shows a modal to save and close, discard the changes and close, or cancel (also with Escape). |
| `void buscarEnPestana(Pestana & pestana,bool haciaAtras)` | Searches the document for the filter text ignoring ASCII case, counts the matches and selects the next or previous one relative to the cursor, wrapping around to the start or end. |
| `~EditorTextoInterface() = default` | Default destructor; releases the tabs and their editors. |

#### `struct EditorTextoInterface::Pestana`

State of an editor tab: document, normalized path, `TextEditor` control, language name, whether it has unsaved changes, and whether the file changed on disk.

### [`GUI/EditorTexto/EditorTextoInterface.cpp`](../../FunshiEngineGL/src/GUI/EditorTexto/EditorTextoInterface.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `std::string extensionMinusculas(const std::string & ruta)` | Returns the file's extension in lowercase, with the dot. |
| `TextEditor::LanguageDefinition definicionJava()` | Returns a Java language definition for the code editor, based on the C++ one with the Java keywords and known types such as `String`, `List` or `Comportamiento`. |
| `TextEditor::LanguageDefinition definicionKotlin()` | Returns a Kotlin language definition for the code editor, based on the C++ one with the Kotlin keywords. |
| `TextEditor::LanguageDefinition definicionRust()` | Returns a Rust language definition for the code editor, based on the C++ one with the Rust keywords. |
| `TextEditor::LanguageDefinition definicionJson()` | Returns a JSON language definition for the code editor with regular expressions for strings, numbers, identifiers and punctuation, without comments and with the keywords `true`, `false` and `null`. |
| `TextEditor::LanguageDefinition definicionParaRuta(const std::string & ruta,std::string & nombreSalida)` | Returns the language definition for highlighting the file according to its extension (Java, Kotlin, Rust, JSON, C++, C, GLSL, Lua or JavaScript) and writes its display name to `nombreSalida`; for other extensions it returns a plain definition named `HTML`, `CSS`, `Markdown` or `Texto`. |
| `TextEditor::Palette construirPaletaModerna(bool oscuro)` | Builds the code editor's color palette in a dark or light variant; the cursor and the selection take ImGui's active accent color. |
| `std::string textoNormalizado(const TextEditor & editor,const std::string & original)` | Returns the editor's text without the trailing line break that the control adds when the original content did not end with one. |
| `std::string rutaCorta(const std::string & ruta)` | Returns a short form of the path: `carpeta/archivo`, or just the file if it has no parent folder. |
| `std::string minusculasAscii(std::string s)` | Returns the string with the ASCII characters converted to lowercase. |
| `std::string normalizarRutaComparacion(const std::string & ruta)` | Normalizes a path for comparison: canonical or lexically normalized form, with `/` separators. Returns an empty string if the input is empty. |

## GUI/EfectosGUI

Editor windows dedicated to visual effects. Contains the effects workshop, which allows configuring particle profiles and `Transform` animation clips and saving them as JSON files in the project's assets.

### [`GUI/EfectosGUI/AnimacionesParticulasInterface.h`](../../FunshiEngineGL/src/GUI/EfectosGUI/AnimacionesParticulasInterface.h)

#### `class AnimacionesParticulasInterface`

Editor window (effects workshop) derived from `GeneralUserInterface` with two views: one edits a particle profile of its own (lifetime, speed, acceleration, drag, texture and size and color curves) and generates it as `.json` in `Particulas/`; the other edits a `ClipAnimacion` and saves it as `.anim.json` in `Animaciones/`. It does not depend on the scene selection and allows loading existing files by dragging them.

| Function | Description |
|---|---|
| `AnimacionesParticulasInterface()` | Constructor: registers the window with the name `WindowNames::AnimacionesParticulas`, closed by default and without ImGui flags. |
| `void contentGUI() override` | Draws the window content: a bar with a segmented selector between particles and animations, the selected view and, if any, the message of the last operation colored as error or success. |
| `void printGUI() override` | Draws the window with the panels' style if it is open, delegating the content to `contentGUI`. |
| `void pestanaParticulas()` | Draws the particles view: general data, size and color curves, and the file loading and generation area. |
| `void pestanaAnimaciones()` | Draws the animations view: clip name and loop, the list of keyframes with their time, easing and optional channels, buttons to add and remove keyframes, the area to load a dragged `.anim.json` and the button that generates the clip. |
| `void dibujarDatosGenerales()` | Draws the profile's general data box (name, lifetime and speed ranges, acceleration, drag) and the texture field, which accepts a valid image by dragging, storing its relative path, and allows removing it. |
| `void dibujarCurvaTamanos()` | Draws the spawn size curve: a field for the number of points (0 to 64), which resizes the list padding with 1, and a field per point. |
| `void dibujarCurvaColores()` | Draws the spawn color curve: a field for the number of points (0 to 64), which resizes the list padding with opaque white, and an RGBA picker per point. |
| `void dibujarZonaCarga()` | Draws the file box: a drag target that loads a `.json` profile into the editor and reports the result, the file name field and the button that calls `generarPerfil`. |
| `void generarPerfil()` | Saves the profile to `Particulas/<nombre>.json` inside the project's assets root and leaves the result in the window's message. Fails with an error message if the name is empty or has disallowed characters, if there is no open project, if the file already exists or if it cannot be written. |
| `void generarClipAnimacion()` | Saves the clip to `Animaciones/<nombre>.anim.json` inside the assets root, or overwrites the loaded file if the name matches its base, and leaves the result in the window's message. Fails with an error message if the name ends up empty, has disallowed characters, there is no open project or it cannot be written. |

### [`GUI/EfectosGUI/AnimacionesParticulasInterface.cpp`](../../FunshiEngineGL/src/GUI/EfectosGUI/AnimacionesParticulasInterface.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `bool esJson(const char * ruta)` | Indicates whether the path has the `.json` extension, comparing case-insensitively. |
| `std::string quitarSufijoClip(std::string nombre)` | Removes from the name the suffix `.anim.json` or, if it does not have it, `.json` (case-insensitively) and returns the result. |

## GUI/Escenas

Editor window for managing a project's scenes. Lists the scenes in the index, allows opening, creating, renaming, duplicating, deleting and marking the initial scene through modal dialogs, and asks whether to save changes before switching scenes. Accesses the project only through injected callbacks.

### [`GUI/Escenas/PanelEscenas.h`](../../FunshiEngineGL/src/GUI/Escenas/PanelEscenas.h)

#### `struct AccionesEscenas`

Set of callbacks that connect `PanelEscenas` with the project manager: getting the scene index and the current scene, checking whether there are unsaved changes, and opening, creating, duplicating, renaming, deleting and marking a scene as initial. The operations return `false` and an error message when they fail.

#### `class PanelEscenas`

"Escenas" `GeneralUserInterface` window that lists the project scenes with a search filter, highlights the open one and marks the initial one, and offers a context menu per scene. Manages the name, deletion and unsaved changes modal dialogs, which are drawn even when the window is closed, and defers opening or creating scenes until `procesarOperacionDiferida`.

| Function | Description |
|---|---|
| `explicit PanelEscenas(bool visible)` | Creates the window with the name `WindowNames::Escenas`, the given visibility and no ImGui flags; it has no connected actions. |
| `void setAcciones(AccionesEscenas acciones)` | Assigns the callbacks that connect the panel with the project. |
| `void setIconosGUI(IconosGUI * iconos)` | Assigns the icon provider used for each row's scene icon; may be `nullptr`. |
| `bool conectado() const` | Returns `true` if an index callback is assigned, that is, if a project is connected. |
| `const IndiceEscenas::Indice * indice() const` | Returns a pointer to the project's scene index, or `nullptr` if the panel is not connected. |
| `std::string actual() const` | Returns the identifier of the open scene, or an empty string if the panel is not connected. |
| `std::string nombreActual() const` | Returns the visible name of the open scene, or an empty string if the panel is not connected. |
| `void solicitarAbrir(const std::string & id)` | Requests opening scene `id`. Does nothing if there is no connection, the panel is locked or it is already the current scene; if there are unsaved changes it opens the confirmation dialog and otherwise schedules the deferred opening. |
| `void solicitarNueva()` | Clears the name field and opens the new scene dialog, unless the panel is not connected or is locked. |
| `void procesarOperacionDiferida()` | Runs the scene open or creation confirmed during the frame, saving first if that was chosen, and clears the deferred operation. If the action fails it leaves a localized notice with the error to show in the window. |
| `bool hayOperacionDiferida() const` | Returns `true` if a scene open or creation is waiting for `procesarOperacionDiferida`. |
| `void contentGUI() override` | Draws the top bar with the new scene button and the search field, the error notice if any and the box containing the scene list. |
| `void printGUI() override` | If the panel is connected, draws the window when it is visible (with its content disabled while locked) and then draws the active dialogs even if the window is closed. |
| `void setBloqueado(bool bloqueado)` | Locks or unlocks the panel; when locked it does not allow opening or creating scenes and its contents are shown disabled. |
| `bool bloqueado() const` | Returns `true` if the panel is locked. |
| `void dibujarLista()` | Draws one row per scene that passes the filter, with icon, highlight of the open one and initial mark. Double clicking or the Open option requests opening it, and the context menu allows renaming, duplicating, marking as initial or deleting; deletion is disabled for the open scene or the only one. Shows a note if the filter has no results. |
| `void dibujarDialogos()` | Opens the popup of the dialog requested in the frame and draws the active dialog. If the popup was closed from outside, for example with Escape, forgets the dialog and the associated operation. |
| `void dialogoNombre(const char * titulo,Dialogo tipo)` | Draws the modal with a name field to create, rename or duplicate a scene. On accept it trims and validates the name; for a new scene it schedules the creation (going first through the unsaved changes dialog if applicable) and for renaming or duplicating it invokes the action and shows the error if it fails. |
| `void dialogoBorrar()` | Draws the delete confirmation modal for the target scene; on confirmation it invokes the delete action and closes the dialog, or shows the error if it fails. |
| `void dialogoCambiosSinGuardar()` | Draws the modal that asks what to do with the current scene's changes: Save or Discard schedule the deferred operation with or without saving, and Cancel or Escape discard it. |
| `void pedirDialogo(Dialogo d)` | Marks `d` as the active dialog, indicates that its popup must open on the next draw and clears the error. |
| `void cerrarDialogo()` | Deactivates the dialog, clears the error and closes the current ImGui popup. |
| `std::string validarNombre(const std::string & nombre,const std::string & idIgnorar) const` | Validates a scene name and returns the localized error message if it is empty, contains characters invalid in file names or matches another scene other than `idIgnorar`; returns an empty string if it is valid. |
| `void ejecutarPendiente(bool guardar)` | Turns the chosen operation (open or create) into the deferred operation, copying the identifier, the target name and whether it must be saved first; does nothing if there is no operation. |
| `std::string nombreDe(const std::string & id) const` | Returns the name of the scene with identifier `id`, or the `id` itself if it is not in the index. |

#### `enum PanelEscenas::Dialogo`

Active modal dialog of the panel: `Ninguno`, `Nueva`, `Renombrar`, `Duplicar`, `Borrar` or `CambiosSinGuardar`.

#### `enum PanelEscenas::Pendiente`

Operation that runs after the unsaved changes dialog is answered or that is deferred until the end of the frame: `Ninguno`, `Abrir` or `Crear`.

### [`GUI/Escenas/PanelEscenas.cpp`](../../FunshiEngineGL/src/GUI/Escenas/PanelEscenas.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `std::string recortar(const std::string & s)` | Returns the string without spaces, tabs or line breaks at the beginning and end; returns an empty string if it only contains those characters. |
| `const char * idPopup(int dialogo)` | Returns the fixed ImGui identifier (`###dlgEscena...`) of the popup corresponding to the given dialog index, or an empty string for index 0. |
| `std::string tituloPopup(Texto texto,int dialogo)` | Returns the localized title of `texto` concatenated with the popup's fixed identifier, so that the visible title can change language without changing the ImGui identifier. |

## GUI/EspaciosTrabajo

The editor's fullscreen workspaces, chosen with `EspacioTrabajoEditor`: the animation state graph editor (`EditorAnimaciones`), the pixel-by-pixel sprite editor (`EditorSprites`) and the GLSL screen effects workshop (`EditorEfectos`). Includes the visual sprite browser with asynchronous thumbnails and its pure listing and selection logic.

### [`GUI/EspaciosTrabajo/EditorAnimaciones.h`](../../FunshiEngineGL/src/GUI/EspaciosTrabajo/EditorAnimaciones.h)

#### `class EditorAnimaciones`

Full-screen workspace for creating and editing animation state graphs (`.animgraph.json`). Shows a canvas of nodes and transitions with zoom and panning, a panel with the linked object, the files and the parameters, an inspector of the selected state or transition, and a live preview with `MaquinaEstadosAnimacion`; it saves to disk and assigns the graph to `Animador2D`, `AnimadorTransform` or `AnimadorEsqueletico`, asking for confirmation before losing changes.

| Function | Description |
|---|---|
| `EditorAnimaciones()` | Creates the editor with a new graph whose initial state is of type `Sprite2D`. |
| `~EditorAnimaciones()` | Releases the preview texture. |
| `EditorAnimaciones(const EditorAnimaciones &) = delete` | Deleted copy constructor: `EditorAnimaciones` cannot be copied. |
| `EditorAnimaciones & operator =(const EditorAnimaciones &) = delete` | Deleted copy assignment operator: `EditorAnimaciones` cannot be copied. |
| `void setSceneRegistry(SceneRegistry * scene)` | Sets the scene in which linked objects are looked up. |
| `void configurarProyecto(const std::string & raizAssets,DimensionProyecto dimension)` | Resets the editor for a project: sets the dimension, unbinds the object, discards pending actions, filters, the preview texture and the sprite browser, creates a graph with the project's default type and rescans its files. |
| `void setDimensionProyecto(DimensionProyecto dimension)` | Changes the project dimension and, if the graph is the default empty one, adjusts the type of its initial state (`Sprite2D` in 2D, `Esqueletico` in 3D). |
| `DimensionProyecto dimensionProyecto() const` | Returns the dimension (2D or 3D) of the configured project. |
| `const std::vector<std::string> & archivosGrafoProyecto() const` | Returns the absolute paths of the `.animgraph.json` files found in the project. |
| `const GrafoAnimacion & grafoActual() const` | Returns the animation graph being edited. |
| `void abrirParaObjeto(GameObject * objeto)` | Binds the object and opens the graph already assigned to its animator; if it has none or it cannot be loaded, it creates a new graph of the animator's type with the initial state configured from the component (frames, texture, clip, speed, blend). |
| `bool abrirArchivo(const std::string & rutaAbsoluta)` | Loads the graph from the JSON file, replaces the current one, updates the name and selection, marks the graph as saved, and restarts the preview. Returns `false` and shows the error if loading fails. |
| `static ModoConfirmacionGrafo evaluarConfirmacion(bool sucio,bool vacioPorDefecto,AccionPendienteGrafo accion)` | Decides how to handle an action: `GuardarODescartar` if there are unsaved changes, `ConfirmarNuevo` if a new graph is requested and the current one is not the default empty one, and `EjecutarDirecto` in other cases or without an action. |
| `void solicitarNuevoGrafo()` | Creates a new graph immediately or, if confirmation is required, leaves it as a pending action and requests opening the modal. |
| `void solicitarAbrirArchivo(const std::string & rutaAbsoluta)` | Opens the file immediately or leaves it pending confirmation if there are unsaved changes; does nothing if the path is empty or it is the same open file without changes. |
| `void solicitarAbrirParaObjeto(GameObject * objeto)` | Opens the object's graph immediately or stores its id as an action pending confirmation if there are unsaved changes. |
| `AccionPendienteGrafo accionPendiente() const` | Returns the action awaiting confirmation. |
| `bool modalConfirmacionPendiente() const` | Returns `true` if the confirmation modal must open on the next draw. |
| `void renderizarPantallaCompleta(float x,float y,float ancho,float alto)` | Reconfigures or rescans the project if the assets root changed, advances the preview and draws in the given rectangle a fixed window with the top bar (Ctrl+S saves), the left panel, the central canvas and the inspector with the preview, plus the sprite browser and the modals. |
| `bool tieneCambiosSinGuardar() const` | Returns `true` if the graph has unsaved changes. |
| `const std::string & rutaAbierta() const` | Returns the path of the open file, or empty if the graph has not been saved. |
| `TipoEstadoAnimacion tipoPorDefectoProyecto() const` | Returns `Sprite2D` in 2D projects and `Esqueletico` in 3D projects. |
| `void nuevoGrafo()` | Creates a new graph with the project's default state type. |
| `void nuevoGrafo(TipoEstadoAnimacion tipoInicial)` | Replaces the graph with a default one with the initial state of the given type, selects it, clears the open path, restores the name `controlador` and resets the preview. |
| `bool guardarActual()` | If the open file keeps its name, overwrites it and reloads the graph in the animators of the linked object that use it; otherwise, saves with `guardarComo`. Returns `false` and shows the error if the write fails. |
| `bool guardarComo(const std::string & nombreBase)` | Creates the `Animaciones` folder if missing and writes the graph as `<nombre>.animgraph.json`, which becomes the open file. Returns `false` and shows the error if it fails. |
| `void asignarAObjetoVinculado()` | Saves the graph if needed and assigns its relative path to the linked object's animator, marking it as modified; reports an error if there is no object or it has no animator. |
| `GameObject * resolverObjetoVinculado() const` | Returns the scene object with the linked id, or `nullptr`. |
| `void refrescarArchivosProyecto()` | Recursively walks the assets root and rebuilds, sorted, the lists of graphs (`.animgraph.json`), clips (`.anim.json`) and textures (`.png`, `.jpg`, `.jpeg`, `.tga`), and computes the canonical form of each graph, which the list uses to highlight the open one. |
| `void dibujarBarraSuperior()` | Draws the bar with the graph's name and its change mark, the New, Save, add state, Center view and Assign to object buttons, and the status message. |
| `void dibujarPanelIzquierdo(float ancho)` | Draws the left panel with the linked object selector, the filterable list of the project's graphs and the parameter editing, whose values also control the live preview. |
| `void dibujarCanvasCentral()` | Draws the canvas with grid, zoom and pan, the transitions as arcs with a draggable handle, the Any State node and the state nodes with their ports, and handles dragging nodes, creating, selecting and deleting transitions and the context menu. |
| `void dibujarInspectorDerecho(float ancho)` | Draws the inspector of the selected state (name, type, texture and frames, clip, speed, blend, bones) or of the selected transition (blend, curve and conditions), applying the changes to the graph. |
| `void dibujarVistaPrevia(float ancho)` | Draws the preview with the active state, the pause and restart buttons and, for sprite states, the current frame of the texture over a checkerboard. |
| `void actualizarPreview(float dt)` | If the preview is playing, evaluates the machine's transitions and, for sprite states, advances the frames according to the FPS, looping or flagging the end of the clip. Before evaluating it invalidates the machine's indices, because the editor modifies the graph in place. |
| `void asegurarTexturaPreview(const std::string & rutaTextura)` | Loads as the preview texture the given image or, if it is empty, that of the linked object's `SpriteRenderer`; does nothing if it is already loaded and frees the previous one when it changes. |
| `void liberarTexturaPreview()` | Destroys the preview texture in the render backend and forgets its path and dimensions. |
| `void sincronizarPreviewMaquina(bool reiniciar=false)` | With `reiniciar`, resets the preview machine with the graph and sets the frame back to zero; otherwise, only updates its reference to the graph. |
| `void marcarSucio()` | Marks the graph as having unsaved changes and updates the reference of the preview machine. |
| `bool grafoEsVacioPorDefecto() const` | Returns `true` if the graph has not been saved, has no changes and has at most one state, with no transitions or parameters. |
| `void limpiarEstadoInteraccion()` | Cancels any node or handle drag, transition creation and the canvas context menu. |
| `void ejecutarAccionPendiente()` | Clears the pending action and executes it: creates a new graph, opens the saved file or opens the object's graph if it still exists. |
| `void dibujarModales()` | Draws the confirmation modal: for a new graph it offers Create new or Cancel; with unsaved changes it offers Save (and continue if saved), Discard or Cancel. |

#### `enum EditorAnimaciones::AccionPendienteGrafo`

Action awaiting user confirmation: `Ninguna`, `NuevoGrafo`, `AbrirArchivo` or `AbrirObjeto`.

#### `enum EditorAnimaciones::ModoConfirmacionGrafo`

Result of evaluating an action: `EjecutarDirecto`, `ConfirmarNuevo` (ask for confirmation to replace the graph) or `GuardarODescartar` (there are unsaved changes).

### [`GUI/EspaciosTrabajo/EditorAnimaciones.cpp`](../../FunshiEngineGL/src/GUI/EspaciosTrabajo/EditorAnimaciones.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `std::string aMinusculas(std::string s)` | Returns a copy of `s` with each ASCII character converted to lowercase. |
| `bool terminaCon(const std::string & texto,const std::string & sufijo)` | Returns `true` if `texto` ends with `sufijo`. |
| `std::string quitarSufijoGrafo(std::string nombre)` | Returns the name without the `.animgraph.json` or `.json` extension, case-insensitively; if it has neither, returns it as is. |
| `std::string carpetaAnimacionesProyecto()` | Returns the `Animaciones` folder under the configured assets root or, if there is none, under the current directory. |
| `const char * nombreTipoEstado(TipoEstadoAnimacion t)` | Returns the visible name of the state type: `Sprite 2D`, `Transform` or `Esqueletico`. |
| `const char * nombreTipoParam(TipoParametroAnimacion t)` | Returns the visible name of the parameter type: `Bool`, `Int`, `Float` or `Trigger`. |
| `const char * nombreOperador(OperadorCondicionAnim op)` | Returns the visible text of a transition condition's operator (`es true`, `==`, `>=`, `disparado`, etc.). |
| `void dibujarPuntaFlecha(ImDrawList * dl,ImVec2 punta,GeometriaGrafoAnimacion::Vec2Anim tangente,ImU32 color,float tamano)` | Draws a filled triangle with its vertex at `punta`, oriented according to the tangent and of the given size. |
| `void dibujarArcoCuadratico(ImDrawList * dl,ImVec2 pIni,ImVec2 ctrl,ImVec2 pFin,ImVec2 pMid,GeometriaGrafoAnimacion::Vec2Anim tangMid,GeometriaGrafoAnimacion::Vec2Anim tangFin,ImU32 color,float grosor,float escalaFlecha)` | Draws a quadratic Bézier curve between the start and end points with its control point, and arrowheads at the midpoint and at the end. |
| `bool tieneAlgunAnimador(GameObject * obj)` | Returns `true` if the object has an `Animador2D`, `AnimadorTransform` or `AnimadorEsqueletico` component. |
| `bool esTemaOscuro()` | Returns `true` if the ImGui style's text color is light, which indicates a dark theme. |
| `ImVec4 acentoConAlfa(float alfa)` | Returns the style's accent color (that of `CheckMark`) with the given alpha. |
| `ImVec4 colorConAlfa(const ImVec4 & base,float alfa)` | Returns the base color with the alpha replaced. |
| `ImU32 textoSobre(const ImVec4 & fondo)` | Returns a dark or light text color readable over the given background according to its luminance. |
| `void dibujarFondoAjedrez(ImDrawList * dl,const ImVec2 & minP,const ImVec2 & maxP,float celda)` | Fills the rectangle with a checkerboard pattern of cells of the given size, with tones according to the light or dark theme. |

### [`GUI/EspaciosTrabajo/EditorAnimacionesModales.cpp`](../../FunshiEngineGL/src/GUI/EspaciosTrabajo/EditorAnimacionesModales.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `bool rutasMismoArchivo(const std::string & a,const std::string & b)` | Returns `true` if both non-empty paths are equal or point to the same file according to their canonical form. |

### [`GUI/EspaciosTrabajo/EditorEfectos.h`](../../FunshiEngineGL/src/GUI/EspaciosTrabajo/EditorEfectos.h)

#### `class EditorEfectos`

Effects workspace for editing screen effects. Lists the project's fragment shaders, allows creating one from a template, editing it with GLSL highlighting and seeing it compiled live with `VistaPreviaEfecto` over a test image with the uniforms it declares; it can add it as an `EfectoPantalla` component to the selected object.

| Function | Description |
|---|---|
| `EditorEfectos()` | Creates the editor with a `VistaPreviaEfecto` on the active render backend. |
| `~EditorEfectos()` | Calls `destruir`, releasing the preview resources. |
| `void configurarProyecto(const std::string & raizAssets)` | Sets the project's assets root, closes the open document, clears messages and compilation errors and lists the shaders again. |
| `void bindEditor(SceneRegistry * escena,EditorController * editor)` | Sets the scene and the editor controller used to add the effect to the selected object. |
| `void setTextureManager(TextureManager * texturas)` | Sets the texture manager used by the preview to load images. |
| `bool abrirArchivo(const std::string & rutaAbsoluta)` | Opens the given shader; if there are unsaved changes it leaves it pending and asks for confirmation. Returns `true` if it was already open or ended up open, and `false` if it was left pending or failed. |
| `void renderizarPantallaCompleta(float x,float y,float ancho,float alto)` | Draws in the given rectangle a fixed window with the top bar, the shader list, the text editor in the center, the preview on the right and the modals. |
| `void destruir()` | Releases the preview's GL resources and marks that it must be recompiled; must be called with the GL context alive. |
| `bool tieneCambiosSinGuardar() const` | Returns `true` if there is an open file whose text differs from the saved one. |
| `const std::string & rutaAbierta() const` | Returns the path of the open shader, or empty if there is none. |
| `void refrescarLista(bool forzar)` | Traverses the assets root (skipping hidden folders and `build`) and lists, sorted, up to 500 effect files; without `forzar`, it does so at most every two seconds. |
| `void abrirAhora(const std::string & ruta)` | Opens the file in a `DocumentoTexto` and creates a GLSL text editor with the palette according to the theme; flags it for recompilation and clears the test values. If it cannot be opened, it shows the error. |
| `bool guardar()` | Writes the editor's text to the open file, preserving the original's lack of a trailing newline. Returns `false` if there is no file or the write fails. |
| `void crearNuevo()` | Creates in the `Efectos` folder a file with the effect template and the entered name, refreshes the list and opens it; reports an error if the name is invalid, the file already exists or it cannot be written. |
| `void agregarAlSeleccionado()` | Adds to the selected object, through an undoable command, an `EfectoPantalla` with the open shader and its parameters initialized with the test values. |
| `void dibujarBarraSuperior()` | Draws the bar with the shader's name and its change mark, the New, Save (enabled with changes) and Reload buttons, and the last message. |
| `void dibujarLista(float alto)` | Draws the left panel with the search box and the list of shaders by relative path, highlighting the open one; clicking a row opens it. |
| `void dibujarEstadoVacio()` | Draws a centered card indicating that a shader must be chosen. |
| `void dibujarBarraEstado()` | Draws the editor footer with the file name and the cursor's line, column and total line count. |
| `void dibujarEditor(float alto)` | Draws the GLSL text editor (or the empty state), reloads the file if it changed on disk without local changes, saves with Ctrl+S, marks for recompilation on edit and shows the compilation errors and the status bar. |
| `void dibujarVista(float alto)` | Recompiles the fragment after 400 ms without changes, reflects its uniforms and draws the 16:9 preview with the compilation status, the test image, intensity, time pause, generic parameters, test values and the button to add it to the selected object. |
| `void dibujarValoresPrueba()` | Draws a section with one field per reflected uniform according to its type (float, vectors, color or texture) to edit the test values. |
| `void dibujarModales()` | Draws the modal to create a new effect with its file name and the unsaved changes modal with the Save, Discard or Cancel options before opening another file. |

### [`GUI/EspaciosTrabajo/EditorEfectosVista.cpp`](../../FunshiEngineGL/src/GUI/EspaciosTrabajo/EditorEfectosVista.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `bool esImagen(const std::string & ruta)` | Returns `true` if the extension is `.png`, `.jpg`, `.jpeg`, `.bmp` or `.tga`. |
| `void sincronizarPaletaEditor(TextEditor & editor)` | Applies to the text editor the dark or light palette according to the current theme, with the background in the widgets' field color. |

### [`GUI/EspaciosTrabajo/EditorSprites.h`](../../FunshiEngineGL/src/GUI/EspaciosTrabajo/EditorSprites.h)

#### `enum HerramientaSprite`

Active tool of the sprite editor: `Pincel`, `Borrador`, `Cubeta`, `Cuentagotas`, `Linea`, `Rectangulo`, `Elipse` or `Seleccion`.

#### `class EditorSprites`

Full-screen workspace for creating and editing PNG sprites pixel by pixel or sprite sheets. Keeps a `LienzoSprite` with undo and redo synchronized with a GPU texture, drawing tools with symmetry, rectangular selection, primary and secondary colors with a palette and recent colors, transformations, a list of the project's images and an animated preview; on saving it invalidates the texture in the `TextureManager` so the engine reloads it.

| Function | Description |
|---|---|
| `EditorSprites()` | Creates the editor with a transparent 32×32 pixel canvas. |
| `~EditorSprites()` | Releases the canvas's GPU texture. |
| `EditorSprites(const EditorSprites &) = delete` | Deleted copy constructor: `EditorSprites` cannot be copied. |
| `EditorSprites & operator =(const EditorSprites &) = delete` | Deleted copy assignment operator: `EditorSprites` cannot be copied. |
| `void setTextureManager(TextureManager * manager)` | Sets the texture manager whose entries are invalidated when a sprite is saved. |
| `void setOnSpriteGuardado(std::function<void (const std::string &)> cb)` | Sets the optional callback that receives the absolute path of each saved PNG. |
| `bool abrirArchivo(const std::string & rutaAbsoluta)` | Refreshes the file list and loads the image into the canvas, updating the name and framing. Returns `false` and shows the error if it could not be loaded. |
| `void nuevoLienzo(int ancho,int alto,ColorPixel relleno={0, 0, 0, 0})` | Creates in memory a canvas of the given dimensions filled with the given color, without an associated file and with the name `nuevo_sprite`. |
| `void renderizarPantallaCompleta(float x,float y,float ancho,float alto)` | Reconfigures or rescans the project if the assets root changed, synchronizes the canvas texture and draws in the given rectangle a fixed window with shortcuts, top bar, side panels, central canvas and modals. |
| `void configurarProyecto(const std::string & raizAssets)` | Resets the editor for a project: cancels strokes, selection and modals, creates an unmodified transparent 32×32 canvas and rescans the images in the given root. |
| `bool tieneCambiosSinGuardar() const` | Returns `true` if the canvas has unsaved changes. |
| `const std::string & rutaAbierta() const` | Returns the path of the open file, or empty if the canvas has not been saved. |
| `const std::vector<std::string> & archivosProyecto() const` | Returns the absolute paths of the images found in the project. |
| `bool guardarActual()` | If the open file keeps its name, overwrites the PNG and notifies its reload; otherwise, saves with `guardarComo`. Returns `false` and shows the error if the write fails. |
| `bool guardarComo(const std::string & nombreBase)` | Creates the `Sprites` folder if missing, saves the canvas as `<nombre>.png`, leaves it as the open file and notifies the texture reload. Returns `false` and shows the error if it fails. |
| `void notificarRecargaTextura(const std::string & rutaAbsoluta)` | Invalidates the texture in the texture manager by its absolute and relative path and invokes the stored sprite callback. |
| `void refrescarArchivosProyecto()` | Recursively walks the assets root and rebuilds, sorted, the list of `.png`, `.jpg`, `.jpeg`, `.bmp` and `.tga` images, and computes the canonical form of each one, which the list uses to highlight the open one. |
| `void sincronizarTexturaGpu()` | If the canvas version or size changed, updates its RGBA texture with nearest filtering in the render backend, recreating it when the dimensions change. |
| `void liberarTexturaGpu()` | Destroys the canvas texture in the render backend and resets its dimensions and version. |
| `void encuadrarEnCanvas(float canvasAncho,float canvasAlto)` | Computes an integer zoom (between 1 and 32) that makes the sprite fill 78 % of the canvas area and centers it. |
| `void manejarAtajosTeclado()` | With no active text field, handles Ctrl+S (save), Ctrl+Z and Ctrl+Y (undo and redo), the keys of each tool, X (swap colors), Escape (clear the selection) and Delete (delete the selection). |
| `void dibujarBarraSuperior()` | Draws the bar with the file name and its change mark, the New, Save, Undo, Redo and Frame buttons and the status message. |
| `void dibujarPanelIzquierdo()` | Draws the left panel with the tools and their options (size, fill, symmetries, clear selection), the transformations (flip, rotate, resize) and the filterable list of the project's images. |
| `void dibujarCanvasCentral()` | Draws the canvas with cursor-centered zoom and pan, checkerboard background, the texture, the pixel and sprite sheet grids, applies the active tool when drawing (right click picks the color) and shows the shape preview, the cursor and a bottom indicator. |
| `void dibujarPanelDerecho()` | Draws the right panel with the primary and secondary colors, the base palette, the recent colors and the animated preview of the sprite sheet with its FPS. |
| `void dibujarModales()` | Draws the new sprite modal (width, height and transparent background) and the resize modal (new size, with or without nearest-neighbor rescaling). |
| `ColorPixel colorPrimarioPx() const` | Returns the primary color converted to RGBA bytes. |
| `ColorPixel colorSecundarioPx() const` | Returns the secondary color converted to RGBA bytes. |
| `void setColorPrimario(ColorPixel c)` | Sets the primary color from an RGBA byte color. |
| `void registrarColorReciente(ColorPixel c)` | Moves or inserts the color at the front of the recent colors, without duplicates and with a maximum of 12. |

### [`GUI/EspaciosTrabajo/EditorSprites.cpp`](../../FunshiEngineGL/src/GUI/EspaciosTrabajo/EditorSprites.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `std::string aMinusculas(std::string s)` | Returns a copy of `s` with each ASCII character converted to lowercase. |
| `std::string quitarExtensionPng(std::string nombre)` | Returns the name without the `.png` extension (case-insensitively); if it does not have it, returns it as is. |
| `std::string carpetaSpritesProyecto()` | Returns the `Sprites` folder under the configured assets root or, if there is none, under the current directory. |
| `const char * nombreHerramienta(HerramientaSprite h)` | Returns the visible name of the tool with its shortcut, for example `Pincel (B)`. |
| `std::uint8_t floatAByte(float v)` | Converts a color component in [0, 1] to a byte in [0, 255], rounded and clamped. |
| `bool esTemaOscuro()` | Indicates whether the active ImGui theme is dark, comparing the luminance of the text color with 0.5. |
| `ImVec4 acentoConAlfa(float alfa)` | Returns the ImGui style's accent color (`ImGuiCol_CheckMark`) with opacity `alfa`. |
| `ImVec4 colorConAlfa(const ImVec4 & base,float alfa)` | Returns color `base` with its alpha channel replaced by `alfa`. |
| `void dibujarFondoAjedrez(ImDrawList * dl,const ImVec2 & minP,const ImVec2 & maxP,float celda)` | Draws in `dl` a checkerboard background of alternating squares with side `celda` within the rectangle `minP`-`maxP`, with light or dark tones according to the editor's active theme. |

### [`GUI/EspaciosTrabajo/EspacioTrabajo.h`](../../FunshiEngineGL/src/GUI/EspaciosTrabajo/EspacioTrabajo.h)

#### `enum EspacioTrabajoEditor`

Active workspace of the editor, chosen from the toolbar: `Escena`, `Animaciones`, `Sprites` or `Efectos`.

### [`GUI/EspaciosTrabajo/ExploradorSprites.h`](../../FunshiEngineGL/src/GUI/EspaciosTrabajo/ExploradorSprites.h)

#### `class ExploradorSprites`

Reusable modal dialog for browsing the project's asset folders with thumbnails and choosing an image (optionally as a sprite sheet with columns and rows) or several separate images. Decodes the thumbnails on the shared thread pool and uploads them as textures from the render thread.

| Function | Description |
|---|---|
| `ExploradorSprites() = default` | Default constructor: explorer closed, with no folder or thumbnails. |
| `~ExploradorSprites()` | Calls `liberarMiniaturas`, destroying the thumbnail textures. |
| `ExploradorSprites(const ExploradorSprites &) = delete` | Deleted copy constructor: `ExploradorSprites` cannot be copied. |
| `ExploradorSprites & operator =(const ExploradorSprites &) = delete` | Deleted copy assignment operator: `ExploradorSprites` cannot be copied. |
| `void abrir(const std::string & raizAssets,const std::string & rutaRelativaInicial="",int columnasActual=1,int filasActual=1)` | Opens the explorer under `raizAssets`: if there is an initial path it navigates to its folder and preselects it, otherwise it keeps the last visited folder (clamped to the root); takes the current columns and rows (sprite sheet if either is greater than 1) and lists the folder. |
| `bool dibujar(ExploradorSpritesDatos::Resultado & out)` | Uploads the decoded thumbnails and draws the modal with breadcrumbs, search box, subfolders, a grid of selectable thumbnails and sprite sheet options. Returns `true` on the frame in which the user confirms (button or double click) and leaves the choice in `out`; on close it releases the thumbnails. |
| `void liberarMiniaturas()` | Invalidates the decodings in progress by incrementing the generation, discards those already ready and destroys all the thumbnail textures in the render backend. |
| `void reiniciarProyecto()` | Releases the thumbnails and returns the whole state (root, folder, filter, entries, selection and sprite sheet options) to its initial values. |
| `void recargarEntradas()` | Lists again the subfolders and images of the current folder applying the text filter. |
| `void drenarMiniaturasListas()` | Takes up to six decoded thumbnails per frame, discards those from previous generations or already loaded, and creates their RGBA textures with nearest filtering. |
| `Rendering::Backend::Handle obtenerMiniatura(const std::string & rutaAbsoluta)` | Returns the image's thumbnail texture if it already exists; otherwise, queues in the shared pool its decoding with `stbi_load` and downscaling to 128 pixels per side, and returns `kInvalidHandle` in the meantime. |

#### `struct ExploradorSprites::MiniaturaDecodificada`

Thumbnail decoded in the background: path, generation in which it was requested, dimensions and RGBA pixels of up to 128 pixels per side.

#### `struct ExploradorSprites::EstadoMiniaturasAsync`

State shared with the decoding tasks: mutex, queue of ready thumbnails and atomic generation counter that invalidates previous requests.

### [`GUI/EspaciosTrabajo/ExploradorSpritesDatos.h`](../../FunshiEngineGL/src/GUI/EspaciosTrabajo/ExploradorSpritesDatos.h)

#### `struct ExploradorSpritesDatos::Entrada`

Entry of the explorer listing: name, path relative to the assets root (with `/`), absolute path and whether it is a folder.

#### `struct ExploradorSpritesDatos::Resultado`

Confirmed choice in the explorer: whether it was confirmed, whether the image is used as a sprite sheet with its columns and rows, and the chosen relative paths.

#### Free and internal functions

| Function | Description |
|---|---|
| `inline std::string aMinusculas(std::string texto)` | Returns the text converted to lowercase. |
| `inline bool esImagenSprite(const std::string & ruta)` | Returns `true` if the extension is `.png`, `.jpg`, `.jpeg`, `.tga` or `.bmp`, case-insensitively. |
| `inline bool coincideFiltro(const std::string & nombre,const std::string & filtro)` | Returns `true` if the filter is empty or appears in the name, case-insensitively. |
| `inline std::filesystem::path acotarACarpetaRaiz(const std::string & raizAssets,const std::string & carpeta)` | Returns the canonical folder if it exists and is inside `raizAssets`; if it does not exist, is empty or lies above the root, it returns the root. With an empty root it returns an empty path. |
| `inline std::vector<Entrada> listarCarpeta(const std::string & raizAssets,const std::string & carpetaActual,const std::string & filtro="")` | Lists the current folder bounded to the root: first the subfolders and then the sprite images, each group sorted by name case-insensitively, skipping hidden ones and applying the filter. |
| `inline std::vector<std::string> partesMigas(const std::string & raizAssets,const std::string & carpetaActual)` | Returns the path segments for the navigation breadcrumbs: the root's name (or `Assets`) followed by each folder down to the current one. |
| `inline std::string rutaDesdeMiga(const std::string & raizAssets,const std::vector<std::string> & partes,int indice)` | Returns the absolute path of the folder corresponding to breadcrumb `indice` (0 = the root). |
| `inline void aplicarSeleccionClick(std::vector<std::string> & seleccion,std::string & ancla,const std::vector<std::string> & ordenImagenes,const std::string & ruta,bool conCtrl,bool conShift)` | Applies a click on an image: with Shift and an anchor it selects the range between both, with Ctrl it toggles the image, and without modifiers it leaves it as the only selection; updates the anchor except for the range. |

## GUI/Estadisticas

Performance statistics overlay on the editor's scene view. Formats the averaged frame counters (render, shadows and physics) and draws them with ImGui.

### [`GUI/Estadisticas/OverlayEstadisticas.h`](../../FunshiEngineGL/src/GUI/Estadisticas/OverlayEstadisticas.h)

#### Free and internal functions

| Function | Description |
|---|---|
| `std::vector<std::string> lineas(const Rendering::EstadisticasCuadro & promedio)` | Returns the localized text lines of the statistics box from the averaged counters: frame time and FPS, drawing (ms, calls, triangles), drawn and culled objects, shadows (and reused maps if any), physics (with a warning if it hit the substep cap) and other draw calls. |
| `void dibujar(ImDrawList * lista,float x,float y,float ancho,float alto)` | Draws in the `ImDrawList` a semi-transparent box with the lines of the global average statistics in the top-left corner of the given rectangle, clipped to it; does nothing if the list is null or the rectangle is less than 40 pixels on a side. |

### [`GUI/Estadisticas/OverlayEstadisticas.cpp`](../../FunshiEngineGL/src/GUI/Estadisticas/OverlayEstadisticas.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `std::string miles(unsigned long long n)` | Converts the number to text inserting a space as the thousands separator (for example, 1234567 gives "1 234 567"). |

## GUI/Estado

Editor panels and utilities that report the engine's state: the Console log with the external toolchain, the state of the scene's scripts and diagnostics, plus the query of whether ImGui captures the keyboard or the mouse. Includes pure logic (without ImGui) to format progress bars and group log lines.

### [`GUI/Estado/BarraProgresoTexto.h`](../../FunshiEngineGL/src/GUI/Estado/BarraProgresoTexto.h)

#### Free and internal functions

| Function | Description |
|---|---|
| `inline int porcentaje(std::size_t hecha,std::size_t total)` | Computes the integer percentage in `[0, 100]` of `hecha` over `total`, clamping `hecha` to `total`. Returns 0 when `total` is 0. |
| `inline std::string formatear(std::size_t hecha,std::size_t total,std::size_t ancho=10)` | Builds a text bar of `ancho` characters with `#` proportional to the percentage of `hecha` over `total` and the rest as spaces. Returns an empty string if `total` is 0. |

### [`GUI/Estado/EstadoInterfazImGui.h`](../../FunshiEngineGL/src/GUI/Estado/EstadoInterfazImGui.h)

#### `class EstadoInterfazImGui`

`IEstadoInterfaz` implementation that queries the ImGui context to know whether the interface is capturing the keyboard or the mouse. It is the only point in the engine that reads that ImGui state; the rest uses the abstract interface.

| Function | Description |
|---|---|
| `bool capturaTeclado() const override` | Returns `true` if ImGui requests the keyboard (`WantCaptureKeyboard`) or if any menu or popup is open. Returns `false` if there is no ImGui context. |
| `bool capturaMouse() const override` | Returns `true` if ImGui requests the mouse (`WantCaptureMouse`); returns `false` if there is no ImGui context. |
| `std::string motivoCapturaTeclado() const override` | Returns a readable description of which widget holds the keyboard, delegating to `motivoDeCaptura`; without an ImGui context it returns "sin captura". |

### [`GUI/Estado/EstadoInterfazImGui.cpp`](../../FunshiEngineGL/src/GUI/Estado/EstadoInterfazImGui.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `std::string motivoDeCaptura()` | Returns a text identifying what holds the keyboard in ImGui, in order of priority: a modal popup (with its name), any open menu or popup, a text field being edited or an active widget (with the name of its window); if there is none it returns "sin captura". |

### [`GUI/Estado/LineasConsola.h`](../../FunshiEngineGL/src/GUI/Estado/LineasConsola.h)

#### `enum LineasConsola::Nivel`

Severity level of a Console log line: `Info`, `Aviso` or `Error`; its integer value is used as an index into the per-level filters and counters.

#### `struct LineasConsola::Linea`

Console log line: level, formatted local time (or empty), text on a single line, expanded detail shown when it is selected, and number of grouped repetitions.

#### Free and internal functions

| Function | Description |
|---|---|
| `inline std::vector<Linea> agrupar(const std::vector<Linea> & lineas)` | Groups lines with the same level and text into one, adding up their repetitions. Each group keeps the position, time and detail of its last occurrence, so that the result preserves the order of arrival. |
| `inline std::string unaLinea(std::string texto)` | Returns the text with line feeds, carriage returns and tabs replaced by spaces. |
| `inline std::string horaLocal(const std::string & fechaUtc)` | Converts a UTC date in ISO 8601 format (`AAAA-MM-DDTHH:MM:SS...`) to the machine's local time in `HH:MM:SS` format. Returns an empty string if the date cannot be parsed or converted. |

### [`GUI/Estado/StatusBarInterface.h`](../../FunshiEngineGL/src/GUI/Estado/StatusBarInterface.h)

#### `class StatusBarInterface`

Editor log panel, derived from `GeneralUserInterface`, drawn in the "Registro" tab of the Console. Shows the external toolchain (C++ compiler, javac, libjvm, artifact cache), the state of the scene's scripts and the diagnostics, with per-level filters, search, copying to the clipboard, and clearing with a recoverable backup of the log file.

| Function | Description |
|---|---|
| `const std::vector<LineasConsola::Linea> & obtenerLineasCacheadas()` | Returns the grouped log lines, rebuilding them with `recogerLineas` only if the diagnostics revision, the local state or the language changed, if there is a scene and 500 ms have elapsed since the last refresh, or if the toolchain's asynchronous result arrived (which it takes under its mutex). |
| `std::vector<LineasConsola::Linea> recogerLineas()` | Builds the list of log lines: toolchain data (launches its asynchronous probe in `MotorHilos` the first time, or does it inline if it cannot queue it), the state of each `Script` in the scene, the last 500 diagnostics and the temporary message. Groups repeats, updates the per-level counters and returns the result. |
| `void limpiarRegistro()` | Copies the current content of the diagnostics log file to the backup file, empties the global registry with `limpiarTodo` and deselects the chosen line. |
| `void recuperarRegistro()` | Reads up to 10000 events from the backup file, inserts them before the current content of the diagnostics registry and empties the backup file. |
| `void revisarArchivoLog()` | If the diagnostics log file changed, recomputes the backup path (same name with the `.respaldo.jsonl` extension) and determines whether a non-empty backup exists. |
| `std::string textoRegistroVisible(bool soloElegida)` | Returns as plain text the lines that pass the level and search filters, with the time in brackets and the detail below; with `soloElegida` it includes only the selected line. |
| `explicit StatusBarInterface(bool stateGUI)` | Constructs the panel with the window name `WindowNames::Status`, the initial visibility `stateGUI` and no window flags. |
| `void bindScene(SceneRegistry * scene)` | Associates the scene whose scripts are listed in the log; if it changes, it invalidates the line cache. |
| `void setEditorEventBus(EditorEventBus * bus)` | Stores the non-owning pointer to the editor's `EditorEventBus`. |
| `void setEstadoCompilacion(bool enCurso,const std::string & actual,std::size_t hecha,std::size_t total,const std::vector<ScriptRuntime::ResultadoCarga> & resultados,bool overlayProgreso,bool overlayResultado)` | Receives the script loading state: while there is valid progress it generates a temporary message with a bar and percentage, and stores the current script, the progress and the results, invalidating the cache if they changed. The overlay parameters are ignored. |
| `void mostrarMensaje(const std::string & mensaje)` | Shows `mensaje` as a temporary log line for 4 seconds. |
| `void dibujarBarraRegistro()` | Draws the log's control bar: Clear, Recover (only if there is a backup) and Copy buttons, the level filters with their count and tooltip, and the right-aligned search field. |
| `void contentGUI() override` | Draws the filtered log lines as rows with level symbol, time, truncated text and repetition badge; allows selecting a row to see its detail in a selectable field, copying with Ctrl+C or a context menu, and shows a notice if there are no messages or results. It only draws the lines that fall within the window, with `ImGuiListClipper` in two spans of uniform height; the selected line, taller because of its detail, is drawn separately between them, and the line with its context menu open is drawn even if it is outside the window. |
| `void printGUI() override` | Draws no window of its own: only counts down the temporary message's time and clears it when it expires, invalidating the line cache. |
| `std::size_t lineasDibujadas() const` | Returns how many log lines the last `contentGUI()` drew: those within the window, the selected one and the one with its context menu open. |

#### `struct StatusBarInterface::EstadoToolchainAsync`

State shared between `StatusBarInterface` and the `MotorHilos` task that polls the external tools: a mutex, a `listo` flag and the obtained `ScriptRuntime::EstadoHerramientas` data.

### [`GUI/Estado/StatusBarInterface.cpp`](../../FunshiEngineGL/src/GUI/Estado/StatusBarInterface.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `std::string conFormato(const char * formato,const std::string & valor)` | Applies `snprintf` with the format string `formato` and `valor` as the only `%s` argument, in a 1024-character buffer, and returns the result. |
| `Linea info(std::string texto)` | Creates an `Info`-level `Linea` with the given text converted to a single line. |
| `Nivel nivelDe(NivelDiagnostico nivel)` | Translates a `NivelDiagnostico` to the Console level: `Advertencia` becomes `Aviso`, `Error` and `Critico` become `Error`, and the rest `Info`. |
| `std::string claveLinea(const Linea & l)` | Returns the key that identifies a log line, formed by its numeric level and its text separated by the `\x1f` character; used to remember the selected line. |
| `bool esClaveDe(const Linea & l,const std::string & clave)` | Indicates whether `clave` is the key of the line (the one `claveLinea` returns) without building the string. |

## GUI/Export

The editor's game export interface. The `ExportDialog` modal dialog collects the configuration (Linux, Windows or Android platform, names, icon, digital signature and Android options), launches `GameExporter` on its own thread pool and shows the progress and the result from the `EstadoExportacion` domain state.

### [`GUI/Export/ExportDialog.h`](../../FunshiEngineGL/src/GUI/Export/ExportDialog.h)

#### `class ExportDialog`

Game export modal dialog. Keeps the form fields (names, platform, icon, signature, Android options and device), launches the export with `GameExporter` on its own `MotorHilos`, receives the messages, progress and completion from the export thread through mutex-protected queues, and delegates the process state to `EstadoExportacion`, limiting itself to drawing it.

| Function | Description |
|---|---|
| `explicit ExportDialog(const std::string & proyectoActual="")` | Creates the dialog for the given project and fills in the executable name, the export name and the Android package with values derived from it. |
| `~ExportDialog()` | First destroys the exporter, waiting for its worker thread, before releasing the mutex and the queues. |
| `void render()` | Processes the export thread queues and draws the modal with the corresponding view (without a close button while exporting); when closed it sets `debeCerrarse`. |
| `void setProyectoActual(const std::string & proyecto)` | Changes the project to export and reapplies the default names derived from it. |
| `void seleccionarPlataformaAndroid(bool desplegarAlFinalizar=false)` | Selects Android as the platform, adjusts the export name, sets debug mode without App Bundle, queries the adb devices in the background and, if requested, schedules installing and opening the app at the end when there is a device. |
| `const std::string & proyecto() const` | Returns the name of the project to export; empty if there is none. |
| `const EstadoExportacion & estado() const` | Returns the export's state (phase, result, progress and message). |
| `void iniciarExportacion()` | Checks the project preconditions, builds the `GameExporter` configuration with the form data (including the Android options), validates icon and signing and launches the export in a single-thread pool with callbacks that queue messages. If something fails, leaves the error in the non-exporting state. |
| `Vista vista() const` | Returns the view corresponding to the current phase of the export state. |
| `bool debeCerrarse() const` | Returns `true` when the dialog has closed; its owner must check it after `render` and only then destroy it. |
| `void aplicarValoresPorDefectoProyecto()` | If there is a project, fills in the executable name with the project's, the export name with the `Export` suffix, and the Android package as `com.funshi.<nombre>`. |
| `void refrescarDispositivosAndroid()` | Queues in the shared pool a query of the adb devices in `device` state, unless one is already in progress; the result is collected in `procesarColas`. |
| `void encolarLog(const std::string & msg)` | Queues a log message under the mutex; called from the export thread. |
| `void encolarProgreso(float p,const std::string & etapa)` | Queues a progress update with its stage under the mutex; called from the export thread. |
| `void encolarFinalizado(bool exito,const std::string & msg)` | Queues the end notice with its result and message under the mutex; called from the export thread. |
| `void procesarColas()` | On the interface thread, incorporates the list of adb devices if it arrived and dumps the queued messages, progress updates and completion notices into the `EstadoExportacion`. |
| `void renderFormulario()` | Draws the form: project, names, platform and icon, digital signing depending on the platform (Authenticode, Android keystore or GPG), Android options with device selection and dependency status, the preconditions error and the Export, Export and run, and Cancel buttons. |
| `void renderProgreso()` | Draws the progress view: export name, spinner with the stage, progress bar, log and Close button disabled while exporting. |
| `void renderResultado()` | Draws the result with its copyable message; if it was a successful Android export with an APK, offers to install and run it on the device and shows the deployment result. Allows exporting again or closing. |
| `void renderSpinner(float radius=16.0f,float thickness=3.0f)` | Draws an animated three-quarter-circle arc as an activity indicator and reserves its space in the layout. |

#### `enum ExportDialog::Vista`

View shown by the dialog according to the export phase: `Formulario` (configuration), `Progreso` (export in progress) or `Resultado` (finished with success or error).

#### `struct ExportDialog::LogMsg`

Log message enqueued from the export thread.

#### `struct ExportDialog::ProgresoMsg`

Progress update enqueued from the export thread: progress fraction and stage name.

#### `struct ExportDialog::FinalizadoMsg`

Completion notice enqueued from the export thread: whether it finished successfully, and the final message.

#### `struct ExportDialog::EstadoAdbAsync`

Shared state of the asynchronous adb device query: mutex, whether a query is in progress, whether a result is ready, and the devices found.

### [`GUI/Export/ExportDialog.cpp`](../../FunshiEngineGL/src/GUI/Export/ExportDialog.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `std::string slugPaqueteAndroid(const std::string & nombre)` | Returns the name in lowercase with only alphanumeric characters, to form an Android package name; prepends `juego` if it ends up empty or starts with a digit. |

### [`GUI/Export/ExportDialogVistas.cpp`](../../FunshiEngineGL/src/GUI/Export/ExportDialogVistas.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `void campoRutaSistema(const char * label,const char * id,char * buffer,std::size_t tamano,const char * pista,bool conQuitar)` | Draws a labeled path field with a Browse button, which opens the system file picker and copies the chosen path to the buffer, and optionally a Remove button that clears it. |

## GUI/FileManagerGUI

The project's file browser panels. `TreeFilesInterface` shows the folder tree and `ContentFolderInterface` the entries of the selected folder as cards; they share the selection of `FileManager` and utilities to create, rename, move, copy and import items and publish their relocations on the editor event bus.

### [`GUI/FileManagerGUI/CarpetaPadre.h`](../../FunshiEngineGL/src/GUI/FileManagerGUI/CarpetaPadre.h)

#### Free and internal functions

| Function | Description |
|---|---|
| `inline std::string rutaCarpetaPadre(const std::string & pathRoot,const std::string & pathName,const std::string & nombreRaiz)` | Returns the path of the parent folder of the visible folder (`pathRoot`), or an empty string if the visible folder is the project root or some data is missing; used by the content panel's go-up-a-level button. |

### [`GUI/FileManagerGUI/ContentFolderInterface.h`](../../FunshiEngineGL/src/GUI/FileManagerGUI/ContentFolderInterface.h)

#### `class ContentFolderInterface`

Content panel of the file explorer, derived from `GeneralUserInterface`. Shows the entries of the selected folder as cards (with a cache keyed by the directory's modification date), with a breadcrumb bar, search and size, and allows creating folders, files and scripts, renaming, deleting, dragging to move or copy, importing from the system, and opening files in the corresponding editor.

| Function | Description |
|---|---|
| `std::string crearNuevoElemento()` | Creates the requested item in the visible folder: a folder with `CrearCarpeta`, or a file with the given name; if it is a script, adds the language extension (`.cpp`, `.java`, `.rs`, `.kt`) and fills it with the component template from `FileManager`. Returns an empty string if it was created or the error reason. |
| `void dibujarBarra(FileSelection * sel)` | Draws the panel's bar: button to go up to the parent folder (disabled at the root), breadcrumbs of the path relative to the project that navigate when clicked, search field and the card size slider. |
| `void irACarpeta(FileSelection * sel,const std::string & ruta)` | Navigates to the folder at `ruta`: sets it as the visible path, clears the current folder so that the tree resolves it again, increments the change counter and invalidates the cache. |
| `void recorrer(const std::string & path)` | Draws the cards of the folder `path`, listing the directory again only if the path or its modification date changed. Each card allows selecting, opening with a double click (folders, animations, sprites, text in the engine's editor, configured or system application), a context menu to open, rename and delete, and drag and drop to move or copy with Ctrl. |
| `void importarRutas(const std::vector<std::string> & rutas,const std::string & destino)` | Copies the received paths to the `destino` folder with `ImportarArchivos::pegar`, invalidates the cache, increments the counter if folders were copied and shows in the status bar the imported count or the first error. |
| `void atenderPegadoDelSistema(const std::string & destino)` | If the window has focus, there is no active text field and Ctrl+V is pressed, imports the system clipboard files into `destino`; shows a notice in the status bar if there is no clipboard service, it is not available, or it contains no files. |
| `void invalidarCache()` | Invalidates the entry cache to force a new directory listing in the next frame. |
| `ContentFolderInterface(bool stateGUI,FileManager * fileManager)` | Constructor: registers the window with the name `WindowNames::ShowFolder`, its initial visibility, and the `FileManager` that provides the tree and the selection. |
| `void setIconosGUI(IconosGUI * iconosG)` | Assigns the icon provider used in cards and menus. |
| `void setEditorEventBus(EditorEventBus * bus)` | Assigns the editor event bus on which file openings and relocations are published. |
| `void setStatusBar(StatusBarInterface * barra)` | Assigns the status bar where import and clipboard messages are shown. |
| `void setConsultaArchivoAbierto(std::function<int (const std::string &)> consulta)` | Assigns the function that, given a path, indicates whether the file is open in another panel, in order to mark its card. |
| `void initGUI() override` | Opens the window and draws its menus and modals: context menu to create a script, folder or file and copy existing folders or files, modal for the new item's name, rename modal, modal for the external application by extension, script type selector and confirmation modals for deleting files and folders. |
| `void contentGUI() override` | Executes the confirmed deletions (navigating to the parent folder if the visible one is deleted), imports the files dropped from the system, handles Ctrl+V, draws the bar and the grid, and enables a drop zone for items over the empty space. Left-clicking on empty space clears the selection and right-clicking opens the creation menu. |
| `void endGUI() override` | Closes the ImGui window and restores the style. |
| `void printGUI() override` | Refreshes the `FileManager` tree if the counter changed or there were external changes, and draws the window every frame so that it keeps its position in the dock; the content is drawn if it is visible or there is a selected folder. |

### [`GUI/FileManagerGUI/ContentFolderInterface.cpp`](../../FunshiEngineGL/src/GUI/FileManagerGUI/ContentFolderInterface.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `std::string tipoLegible(const FileManager::EntradaDirectorio & entrada)` | Returns the readable type of a browser entry to show on its card: folder, material, prefab, 3D model, image, audio, tileset, particles, animation, HTML interface, C++/Java/Rust/Kotlin script or project, or the extension in uppercase if the type is not recognized. |

### [`GUI/FileManagerGUI/CrearCarpeta.h`](../../FunshiEngineGL/src/GUI/FileManagerGUI/CrearCarpeta.h)

#### `struct CrearCarpeta::Resultado`

Result of creating a folder: whether it was created and, if not, the reason to show to the user.

#### Free and internal functions

| Function | Description |
|---|---|
| `inline bool nombreValido(const std::string & nombre)` | Returns `true` if the name is not empty, is neither `.` nor `..` and contains neither `/` nor `\`. |
| `inline Resultado crear(FileManager * fileManager,const std::string & rutaPadre,const std::string & nombre)` | Creates the folder `nombre` inside `rutaPadre` with `FileManager::crearCarpeta` and increments the selection's change counter. Returns a `Resultado` with the reason if there is no project, the name is empty, contains separators, an item with that name already exists or the file system rejects the creation. |

### [`GUI/FileManagerGUI/ImportarArchivos.h`](../../FunshiEngineGL/src/GUI/FileManagerGUI/ImportarArchivos.h)

#### `struct ImportarArchivos::Resultado`

Result of importing files or folders: number of items copied, how many were folders, final path of each copy, and reason for each source that could not be copied.

#### Free and internal functions

| Function | Description |
|---|---|
| `inline Resultado pegar(FileManager * fileManager,const std::string & destino,const std::vector<std::string> & rutas)` | Copies each source path to `destino` with a free name generated by `FileManager::nombreUnico`, as a folder or file as appropriate. Returns the `Resultado` with the copies made and the errors. |

### [`GUI/FileManagerGUI/MigasRuta.h`](../../FunshiEngineGL/src/GUI/FileManagerGUI/MigasRuta.h)

#### `struct MigasRuta::Parte`

Breadcrumb bar segment: display name and absolute path accumulated up to that segment.

#### Free and internal functions

| Function | Description |
|---|---|
| `inline std::string sinSeparadorFinal(std::string ruta)` | Returns the path without trailing separators, keeping at least one character. |
| `inline std::vector<Parte> partes(const std::string & raiz,const std::string & nombreRaiz,const std::string & actual)` | Splits the path `actual` into breadcrumb segments from the project's root, with `nombreRaiz` as the first segment; if the path is not inside the root it returns a single segment with its last component. |

### [`GUI/FileManagerGUI/RenombrarElemento.h`](../../FunshiEngineGL/src/GUI/FileManagerGUI/RenombrarElemento.h)

#### `struct RenombrarElemento::Resultado`

Result of the rename modal: whether it was confirmed, the path of the item, the new name, and whether it is a folder.

#### `class RenombrarElemento::Modal`

Rename modal shared by the tree and the content panel: stores the path of the item, whether it is a folder and the edited text, and returns the confirmed name only on the frame of the confirmation.

| Function | Description |
|---|---|
| `void solicitar(const std::string & rutaCompleta,bool esCarpeta,const std::string & nombreActual)` | Records the item to rename and preloads the current name; the modal opens on the next call to `dibujar`. |
| `bool activo() const` | Returns `true` if there is a registered item waiting to be renamed. |
| `Resultado dibujar()` | Draws the rename modal if there is a registered item: a field with the selected name and Rename (or Enter) and Cancel (or Escape) buttons. Returns a confirmed `Resultado` only on the frame in which it is confirmed; if the modal was closed some other way it discards the request. |

#### Free and internal functions

| Function | Description |
|---|---|
| `inline std::string rutaConNombreNuevo(const std::string & ruta,const std::string & nombreNuevo)` | Returns the path with its last component replaced by `nombreNuevo`. |
| `inline void publicarReubicacion(EditorEventBus * bus,const std::string & rutaAnterior,const std::string & rutaNueva)` | Publishes on the bus an `ArchivosReubicados` event with the previous path and the new one; does nothing if the bus is null. |
| `inline bool ejecutar(FileManager * fileManager,EditorEventBus * bus,const std::string & ruta,const std::string & nombreNuevo)` | Renames the item at `ruta` to `nombreNuevo` with `FileManager::renombrar` and publishes the relocation on the bus. Returns `false` if the name is empty, the path does not change or the rename fails. |

### [`GUI/FileManagerGUI/RevisionFiltroArbol.h`](../../FunshiEngineGL/src/GUI/FileManagerGUI/RevisionFiltroArbol.h)

#### `class RevisionFiltroArbol`

Decides when the file tree panel walks the folders again for the item counts, the subfolders and the search filter: when the tree was rescanned, when it is another tree, when the text changed or when the panel was not drawn in the previous frame.

| Function | Description |
|---|---|
| `void invalidar() noexcept` | Marks that the tree changed: the next query asks to recompute. |
| `bool necesitaRecalcular(const void * arbol,const char * filtro,int cuadro)` | Returns `true` if a recompute is needed in frame `cuadro` with that tree and filter (a null filter counts as empty), and records what was used for the next query. |

### [`GUI/FileManagerGUI/SoltarEnCarpeta.h`](../../FunshiEngineGL/src/GUI/FileManagerGUI/SoltarEnCarpeta.h)

#### Free and internal functions

| Function | Description |
|---|---|
| `inline bool ctrlOCmd()` | Returns `true` if Ctrl or the Super (Cmd) key is pressed. |
| `inline bool soltarEnCarpeta(FileManager * fileManager,EditorEventBus * eventoArchivos,const std::string & origen,const std::string & destFolder,bool copiar,std::string * origenCarpetaOut=nullptr)` | Moves or copies (according to `copiar`) item `origen` into `destFolder`. On a move it publishes `ArchivosReubicados`; on success it increments the change counter and returns the source folder in `origenCarpetaOut`. Returns `false` if data is missing, the destination is the same folder or the operation fails. |

### [`GUI/FileManagerGUI/TreeFilesInterface.h`](../../FunshiEngineGL/src/GUI/FileManagerGUI/TreeFilesInterface.h)

#### `class TreeFilesInterface`

Tree panel of the file explorer, derived from `GeneralUserInterface`. Shows the project folders as a tree with a search filter and item count, saves the expansion state per path, and allows creating, renaming, deleting and dragging folders; it synchronizes the selected folder with the content panel through `FileSelection`.

| Function | Description |
|---|---|
| `TreeFilesInterface(bool stateGUI,FileManager * fileManager)` | Constructor: registers the window with the name `WindowNames::BrowseFile`, takes the tree from `FileManager` and leaves the root folder expanded. |
| `TreeFilesInterface(const TreeFilesInterface &) = delete` | Deleted copy constructor: `TreeFilesInterface` cannot be copied. |
| `TreeFilesInterface & operator =(const TreeFilesInterface &) = delete` | Deleted copy assignment operator: `TreeFilesInterface` cannot be assigned. |
| `void setIconosGUI(IconosGUI * iconosG)` | Assigns the icon provider used in rows and menus. |
| `void setEditorEventBus(EditorEventBus * bus)` | Assigns the editor event bus on which file relocations are published. |
| `void initGUI() override` | Opens the window and draws its modals: confirmation to delete a folder (resolved against the current tree), new folder creation and rename, which updates the visible path and the expanded paths and requests a new scan. |
| `void contentGUI() override` | Refreshes the tree if the counter changed or there were external changes, applies the requested navigation, draws the bar with the create button and search, the root folder box with its tree of rows, and finally executes the deferred deletion, first releasing the selection if it was inside the deleted branch. |
| `void endGUI() override` | Closes the ImGui window and restores the style. |
| `void printGUI() override` | Draws the window every frame so that it keeps its position in the dock, and its content only if it is visible. |
| `void refrescarArbol()` | Rescans the `FileManager` tree, takes the new tree, discards the queued deletion, records the change counter already processed and marks the filter to be recomputed. |
| `void aplicarNavegacionPendiente()` | Applies the navigation requested in the selection: resolves the path against the current tree, sets it as the current and visible folder, and expands all its parents. |
| `TreeIG::RowResult drawFolderRow(File * element,bool wasOpen)` | Draws a folder row: selection background, arrow if it has subfolders (forced open when filtering), icon, name and item count. Clicking selects it, it can be dragged as a source and it receives dropped items. Returns whether the node was left open and whether it was toggled. |
| `void prepararFiltro()` | If the tree or the search text changed, or the panel was not drawn in the previous frame, walks the tree and computes, for each folder, the number of children and whether it has subfolders; with an active filter it marks as visible the folders that match and their parents, and flags when there are no matches. If nothing changed, it keeps what was computed. |
| `void menuCarpeta(Carpeta * carpeta)` | Draws a folder's context menu with options to rename and delete (except at the root) and to create a subfolder. |
| `void destinoSoltar(Carpeta * carpeta)` | Makes the last item a drag target: shows a notice when hovering with a dragged path and, on drop, moves the item to the folder with `soltarEnCarpeta`. |
| `void dibujarMenuCrear()` | Draws the create button menu for the selected folder (or the root): new folder or new script; the script is requested from the content panel, which is brought to the front. |
| `std::string etiquetaCarpeta(Carpeta * carpeta) const` | Returns a folder's display name: the visible name of the project root if it is the root, or its folder name otherwise. |

### [`GUI/FileManagerGUI/TreeFilesInterface.cpp`](../../FunshiEngineGL/src/GUI/FileManagerGUI/TreeFilesInterface.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `std::string rutaDe(Carpeta * c)` | Returns the full path of a folder in the tree (`pathRoot` + separator + `pathName`). |
| `std::string rutaDeElemento(File * elemento)` | Returns the full path of an item in the file tree. |
| `void limpiarYLiberarSubarbol(ArbolEnlazado<File * > * arbol,Position<File * > * p,std::set<std::string> & openPaths)` | Traverses the subtree from `p`, removes its paths from `openPaths`, deletes the tree's nodes in postorder and releases each `File`. |
| `void trasladarPrefijoEnPaths(std::set<std::string> & paths,const std::string & prefixViejo,const std::string & prefixNuevo)` | Replaces in the set of paths the prefix `prefixViejo` with `prefixNuevo` in each path that falls under it. |
| `bool estaEnSubarbol(ArbolEnlazado<File * > * arbol,Carpeta * carpeta,Carpeta * objetivo)` | Returns `true` if `carpeta` is `objetivo` or one of its descendants in the tree, walking up through the parents. |

## GUI/MenusGUI

Implements the editor's start menu with a model-view-presenter scheme: `MenuModel` stores the state and configuration without depending on ImGui, `MenuView` draws the Main, Options and Configure project screens, and `StartMenuPresenter` tells the rest of the engine whether the menu is open or must close. `MenuGUI` is the facade that assembles the three pieces, refreshes the project list from disk and publishes each configuration change on the `EditorEventBus`.

### [`GUI/MenusGUI/MenuGUI.h`](../../FunshiEngineGL/src/GUI/MenusGUI/MenuGUI.h)

#### `class MenuGUI`

Facade of the start menu: owns the `MenuModel`, the `StartMenuPresenter` and the `MenuView`, and exposes the interface used by the main loop (querying or requesting closure, rendering, reading and writing configuration, and project requests). Translates each model change into an `EditorEventBus` event and keeps a cache of the project list and their dimensions based on modification dates.

| Function | Description |
|---|---|
| `MenuGUI(GLFWwindow * window)` | Constructs the model, the presenter and the view (which receives the GLFW window for the Exit button) and subscribes the facade to the model's changes to publish them with `publicarCambio`. |
| `bool ConsultarMenu() const` | Returns `true` if the menu is visible, according to `StartMenuPresenter::MenuEstaActivo`. |
| `void SetMenuActivo(bool abierto)` | Opens the menu in the Main view if `abierto` is `true`; if it is `false` and the menu is visible, closes it by switching the model to the `Ninguna` view. |
| `void Renderizar()` | Draws the active menu screen by delegating to `MenuView::printGUI`, which draws nothing if the menu is not visible. |
| `bool ConsultarCierre()` | Returns `true` only once for each pending close request (consumed by `StartMenuPresenter::DebeCerrar`, which also hides the menu). |
| `void PedirCierre()` | Records a menu close request in the presenter, which is consumed with `ConsultarCierre`. |
| `float getSensibilidadCamara() const` | Returns the mouse camera rotation sensitivity stored in the model. |
| `void setSensibilidadCamara(float sensibilidad)` | Assigns the camera rotation sensitivity in the model; if the value is positive, `SensibilidadCambio` is published on the bus. |
| `float getSensibilidadMovimientoCamara() const` | Returns the movement speed multiplier (WASD) of the editor camera. |
| `void setSensibilidadMovimientoCamara(float sensibilidad)` | Assigns the camera movement multiplier in the model; if it is positive, `SensibilidadMovimientoCambio` is published. |
| `float getVolumenMaestro() const` | Returns the master sound effects volume (0 to 1). |
| `void setVolumenMaestro(float volumen)` | Assigns the master volume in the model; if it is in [0, 1], `VolumenCambio` is published. |
| `float getEscalaInterfaz() const` | Returns the interface scale (0 means automatic according to the monitor). |
| `void setEscalaInterfaz(float escala)` | Assigns the interface scale in the model; if it is 0 or between 0.5 and 4, `EscalaInterfazCambio` is published. |
| `const Apariencia & getApariencia() const` | Returns the editor appearance profile stored in the model. |
| `void setApariencia(const Apariencia & valor)` | Assigns the appearance profile in the model; if it differs from the current one, `AparienciaCambio` is published. |
| `const MapaAtajosEditor & getAtajosEditor() const` | Returns the shortcut map of the global 3D profile. |
| `void setAtajosEditor(const MapaAtajosEditor & valor)` | Replaces the shortcut map of the global 3D profile; if it changes, `AtajosEditorCambio` is published. |
| `const GestorPerfilesAtajosEditor & getPerfilesAtajos() const` | Returns the complete manager of the editor's shortcut profiles. |
| `void setPerfilesAtajos(const GestorPerfilesAtajosEditor & valor)` | Replaces the shortcut profile manager; if it changes, `AtajosEditorCambio` is published. |
| `void reiniciarConfiguracion()` | Resets language, sensitivities, volume, scale, appearance and shortcuts in the model to their default values, which publishes `ReiniciarConfiguracion`. |
| `const std::string & getNombreProyecto() const` | Returns the name of the project selected in the menu. |
| `void setNombreProyecto(const std::string & nombre)` | Assigns the name of the selected project in the model. |
| `const std::string & getProyectoARenombrar() const` | Returns the original name of the project with a pending rename, or an empty string if there is none. |
| `void setProyectoARenombrar(const std::string & nombre)` | Records in the model the original name of the project to rename. |
| `void limpiarProyectoARenombrar()` | Discards the pending rename request. |
| `const std::string & getProyectoAEliminar() const` | Returns the name of the project with a pending deletion, or an empty string if there is none. |
| `void setProyectoAEliminar(const std::string & nombre)` | Records in the model the project whose deletion was confirmed. |
| `void limpiarProyectoAEliminar()` | Discards the pending deletion request. |
| `const std::string & getProyectoADesvincular() const` | Returns the name of the project waiting to be removed from the registry, or an empty string if there is none. |
| `void setProyectoADesvincular(const std::string & nombre)` | Records in the model the project to remove from the registry without deleting its files. |
| `void limpiarProyectoADesvincular()` | Discards the pending unlink request. |
| `const MenuModel::PedidoImportar & getImportacion() const` | Returns the pending project import request (empty folder if there is none). |
| `void limpiarImportacion()` | Discards the pending import request. |
| `void setResultadoImportacion(const MenuModel::ResultadoImportar & resultado)` | Stores in the model the result of the last import so that the view displays it. |
| `MenuModel::SeccionConfig getSeccionConfig() const` | Returns the active section of the Configure project view. |
| `void setSeccionConfig(MenuModel::SeccionConfig seccion)` | Changes the active section of the Configure project view. |
| `MenuModel::AccionProyecto getAccionProyecto() const` | Returns the intent of the user's last project action (`Ninguna`, `Abrir` or `Crear`). |
| `void setAccionProyecto(MenuModel::AccionProyecto accion)` | Records the intent of the last project action. |
| `void limpiarAccionProyecto()` | Sets the project action intent back to `Ninguna`. |
| `DimensionProyecto getDimensionProyecto() const` | Returns the dimension (2D or 3D) chosen for the new project. |
| `void setDimensionProyecto(DimensionProyecto dimension)` | Assigns the dimension chosen for the new project. |
| `const std::string & getUbicacionCrearProyecto() const` | Returns the parent folder chosen to create the project (empty means the default projects folder). |
| `void setUbicacionCrearProyecto(const std::string & ubicacion)` | Assigns the parent folder where the new project will be created. |
| `void limpiarUbicacionCrearProyecto()` | Clears the parent folder chosen to create the project. |
| `const std::string & getUltimoProyectoCreado() const` | Returns the name of the project created in the session, which is prioritized in the recent list. |
| `void setUltimoProyectoCreado(const std::string & nombre)` | Records the name of the project created in the session. |
| `void actualizarProyectos()` | Discovers the projects with `ProjectManager::descubrirProyectos`, obtains the dimension of each one (reusing the cache if the configuration did not change) and computes up to 4 recent ones. Stores in the model names, paths, dimensions and recent projects, and memorizes the modification dates of the projects folder and of the registry. |
| `void refrescarProyectosSiCorresponde()` | Calls `actualizarProyectos` if the list was not loaded, is invalidated or the last created project changed; otherwise, every 2 seconds it compares the existence and modification date of the projects folder and of `proyectos.json`, and refreshes only if either changed. |
| `void invalidarCacheProyectos()` | Marks the project list as outdated so that the next `refrescarProyectosSiCorresponde` reads it again. |
| `const std::string & getIdioma() const` | Returns the active language code (for example `es`). |
| `void setIdioma(const std::string & valor)` | Assigns the language in the model (normalized to its code), which publishes `IdiomaCambio`. |
| `void setEditorEventBus(EditorEventBus * bus)` | Assigns the editor event bus (non-owning) on which configuration changes are published. |
| `void setIconosGUI(IconosGUI * iconos)` | Passes the editor's icon provider to the view; without it the screens are drawn without images. |
| `void publicarCambio(MenuModel::Campo campo)` | Converts a modified field of the model into the corresponding `EditorEvent` (language, sensitivities, volume, scale, appearance, shortcuts or reset) with its current value and publishes it on the bus. Does nothing without a bus or for the `Nombre` field. |

#### `struct MenuGUI::CacheDimensionProyecto`

Entry of the project dimension cache: path of the configuration file, whether it existed, its modification date and the dimension read.

### [`GUI/MenusGUI/MenuModel.h`](../../FunshiEngineGL/src/GUI/MenusGUI/MenuModel.h)

#### `class MenuModel`

Start menu state without ImGui or GLFW dependencies: active view and section, data of the project to create or open, project lists with their path and dimension, rename, deletion, unlink and import requests, and the global configuration (language, sensitivities, volume, scale, appearance and shortcuts). Notifies each configuration change to a single observer through `setOnCampoCambio`.

| Function | Description |
|---|---|
| `void mostrarMenu()` | Sets the view to `Principal`, opening the menu. |
| `void iniciarEstudio()` | Sets the view to `Ninguna`, closing the menu to switch to the editor. |
| `void abrirOpciones()` | Sets the view to `Opciones`. |
| `void abrirConfigProyecto()` | Sets the view to `ConfigProyecto`. |
| `void volver()` | From `Opciones` or `ConfigProyecto` returns to `Principal`; when leaving `ConfigProyecto` it resets the section to `CrearProyecto`. In other views it does nothing. |
| `bool estaVisible() const` | Returns `true` if the active view is not `Ninguna`. |
| `Vista getVista() const` | Returns the active view of the menu. |
| `SeccionConfig getSeccionConfig() const` | Returns the active section of Configure project. |
| `void setSeccionConfig(SeccionConfig seccion)` | Assigns the active section of Configure project. |
| `AccionProyecto getAccionProyecto() const` | Returns the recorded project action intent. |
| `void setAccionProyecto(AccionProyecto accion)` | Records the project action intent. |
| `void limpiarAccionProyecto()` | Sets the project action intent back to `Ninguna`. |
| `DimensionProyecto getDimensionProyecto() const` | Returns the dimension chosen for the new project (3D by default). |
| `void setDimensionProyecto(DimensionProyecto dimension)` | Assigns the new project's dimension. |
| `const std::string & getUbicacionCrearProyecto() const` | Returns the parent folder chosen to create the project. |
| `void setUbicacionCrearProyecto(const std::string & ubicacion)` | Assigns the parent folder in which to create the project. |
| `void limpiarUbicacionCrearProyecto()` | Clears the parent folder chosen to create the project. |
| `const std::string & getNombreProyecto() const` | Returns the name of the selected project ("Nuevo Proyecto" by default). |
| `void setNombreProyecto(const std::string & nombre)` | Assigns the name of the selected project and notifies the observer with `Campo::Nombre`. |
| `const std::vector<std::string> & getProyectosDisponibles() const` | Returns the list of available project names. |
| `void setProyectosDisponibles(const std::vector<std::string> & proyectos)` | Replaces the list of available projects. |
| `const std::vector<std::string> & getProyectosRecientes() const` | Returns the list of recently opened projects. |
| `void setProyectosRecientes(const std::vector<std::string> & proyectos)` | Replaces the list of recent projects. |
| `const std::string & getUltimoProyectoCreado() const` | Returns the name of the last project created in the session. |
| `void setUltimoProyectoCreado(const std::string & nombre)` | Records the name of the last project created in the session. |
| `bool existeProyecto(const std::string & nombre) const` | Returns `true` if the name is in the list of available projects; on Windows it compares case-insensitively and on other systems exactly. An empty name returns `false`. |
| `const std::string & getProyectoARenombrar() const` | Returns the original name of the project with a pending rename. |
| `void setProyectoARenombrar(const std::string & nombre)` | Records the original name of the project to rename. |
| `void limpiarProyectoARenombrar()` | Empties the rename request. |
| `const std::string & getProyectoAEliminar() const` | Returns the name of the project with a pending deletion. |
| `void setProyectoAEliminar(const std::string & nombre)` | Records the project to delete. |
| `void limpiarProyectoAEliminar()` | Empties the deletion request. |
| `const std::string & getProyectoADesvincular() const` | Returns the name of the project waiting to be removed from the registry. |
| `void setProyectoADesvincular(const std::string & nombre)` | Records the project to remove from the registry without deleting its files. |
| `void limpiarProyectoADesvincular()` | Empties the unlink request. |
| `const PedidoImportar & getImportacion() const` | Returns the pending import request. |
| `void pedirImportacion(const std::string & carpeta,const std::string & nombre,bool copiar=false,const std::string & destinoPadre=std::string ())` | Records an import request with folder, name, copy or link mode and destination, and clears the result of the previous import. |
| `void limpiarImportacion()` | Empties the import request. |
| `const ResultadoImportar & getResultadoImportacion() const` | Returns the result of the last import. |
| `void setResultadoImportacion(const ResultadoImportar & resultado)` | Stores the result of the last import. |
| `const std::string & getIdioma() const` | Returns the active language code. |
| `void setIdioma(const std::string & valor)` | Assigns the language, normalizing it with `Localizacion::normalizarIdioma` (accepts codes or full names), and notifies `Campo::Idioma`. |
| `const std::vector<std::string> & getIdiomas() const` | Returns the codes of all `Localizacion` languages, in order, computed only once in a static vector. |
| `const char * traducir(Localizacion::Texto texto) const` | Returns the given text in the active language, resolved by `Localizacion::texto`. |
| `float getSensibilidadCamara() const` | Returns the mouse camera rotation sensitivity (0.15 by default). |
| `void setSensibilidadCamara(float sensibilidad)` | Assigns the camera rotation sensitivity and notifies `Campo::SensibilidadCamara`; ignores values less than or equal to 0. |
| `float getSensibilidadMovimientoCamara() const` | Returns the movement multiplier of the editor camera (1 by default). |
| `void setSensibilidadMovimientoCamara(float sensibilidad)` | Assigns the camera movement multiplier and notifies `Campo::SensibilidadMovimientoCamara`; ignores values less than or equal to 0. |
| `float getVolumenMaestro() const` | Returns the master effects volume (1 by default). |
| `void setVolumenMaestro(float volumen)` | Assigns the master volume and notifies `Campo::VolumenMaestro`; ignores values outside [0, 1]. |
| `float getEscalaInterfaz() const` | Returns the interface scale (0 = automatic). |
| `void setEscalaInterfaz(float escala)` | Assigns the interface scale and notifies `Campo::EscalaInterfaz`; only accepts 0 or values between 0.5 and 4. |
| `const Apariencia & getApariencia() const` | Returns the editor's appearance profile. |
| `void setApariencia(const Apariencia & valor)` | Replaces the appearance profile and notifies `Campo::Apariencia`; if the value equals the current one it does nothing. |
| `const MapaAtajosEditor & getAtajosEditor() const` | Returns the shortcut map of the profile manager's global 3D profile. |
| `void setAtajosEditor(const MapaAtajosEditor & valor)` | Replaces the global 3D shortcut map and notifies `Campo::AtajosEditor`; does nothing if it does not change. |
| `const GestorPerfilesAtajosEditor & getPerfilesAtajos() const` | Returns the shortcut profile manager. |
| `void setPerfilesAtajos(const GestorPerfilesAtajosEditor & valor)` | Replaces the shortcut profile manager and notifies `Campo::AtajosEditor`; does nothing if it does not change. |
| `void setDimensionesProyectos(std::map<std::string,DimensionProyecto> dims)` | Replaces the project name to dimension map. |
| `DimensionProyecto getDimensionDeProyecto(const std::string & nombre) const` | Returns the project's known dimension; if it is not listed and it is the selected project it returns the chosen dimension, and otherwise 3D. |
| `void setRutasProyectos(std::map<std::string,std::string> rutas)` | Replaces the project name to on-disk path map. |
| `const std::string & getRutaDeProyecto(const std::string & nombre) const` | Returns the path of the given project, or an empty string if it is unknown. |
| `void restablecerConfiguracion()` | Resets base language, sensitivities, volume, scale, appearance and shortcut profiles to their default values, keeping the project name, and notifies `Campo::Reiniciar`. |
| `void setOnCampoCambio(OnCampoCambio cb)` | Registers the function invoked with the modified `Campo` on each notified change; replaces the previous observer. |

#### `enum MenuModel::Vista`

Active menu screen: `Principal`, `Opciones`, `ConfigProyecto` or `Ninguna` (menu closed).

#### `enum MenuModel::SeccionConfig`

Active section of the Configure project view: `CrearProyecto`, `Proyectos` or `Importar`.

#### `enum MenuModel::AccionProyecto`

Intent of the user's last project action: `Ninguna`, `Abrir` or `Crear`; it only affects the wording of the project manager's messages.

#### `struct MenuModel::PedidoImportar`

Project import request: source folder, name, whether it is copied (`copiar`) or linked in place, and destination parent folder for the copy. An empty folder indicates that there is no request.

#### `struct MenuModel::ResultadoImportar`

Result of the last import: whether there is a result, whether it succeeded, the localized text to display (with `%s` for the name) and the project name.

#### `enum MenuModel::Campo`

Model field that changed, used in the notification to the observer: `Nombre`, `Idioma`, `SensibilidadCamara`, `SensibilidadMovimientoCamara`, `Apariencia`, `VolumenMaestro`, `EscalaInterfaz`, `AtajosEditor` or `Reiniciar`.

### [`GUI/MenusGUI/MenuView.h`](../../FunshiEngineGL/src/GUI/MenusGUI/MenuView.h)

#### `class MenuView`

Full-screen ImGui view of the start menu, derived from `GeneralUserInterface`. Depending on the active view of the `MenuModel` it draws the main card, the Options window (language, audio, appearance, controls, shortcuts and toolchains) and Configure project (create, list and import projects), and forwards the user's actions to the model or the presenter; it only stores dialog state and text buffers.

| Function | Description |
|---|---|
| `void elegirOrigenImportar(const std::string & ruta)` | Analyzes the chosen folder or file once with `ImportarProyecto::analizarParaRegistro`, stores it as the import source and preloads its name into the buffer. Ignores empty paths (cancelled dialog). |
| `ImTextureID icono(const char * ruta) const` | Returns the icon texture `GUI-Image/<ruta>` from `IconosGUI`, or `ImTextureID_Invalid` if there is no icon provider. |
| `const std::string & fechaModificacion(const std::string & proyecto)` | Returns the most recent modification date between the saved scene and the project configuration, in `dd/mm/aaaa hh:mm` format, or empty if neither exists. Computes the value once per project and reuses it while it does not change. |
| `void renderizarPrincipal()` | Draws the centered main menu card: logo and version, the current project box (type, date and Start studio button, disabled without a project) and the Configure project, Options and Exit rows; Exit flags the GLFW window to close. |
| `void renderizarOpciones()` | Draws the Options window: language selector and Audio, Appearance (scale, grid radius, theme, accent, sky and colors), Controls, Shortcuts (profiles, per-project association, search and key capture) and Projects tabs. Applies each change to the model and offers Back and Reset configuration with modal confirmation. |
| `bool renderizarColoresApariencia(Apariencia & ap)` | Draws the collapsible sections of interface, status and view colors, with a contrast warning, and the management of saved themes (save, apply, delete, export and import). Modifies `ap` and returns `true` if anything changed. |
| `void renderizarPestanaProyectosOpciones()` | Draws the toolchains tab: managed folder, free disk space, cards for the export and testing systems, Android devices, buttons to launch the emulator and scrcpy, and the download progress and log. Rescans the state on start or when a download finishes. The `adb` device list is requested with `ConsultaDispositivosAdb` and shown in the frame it arrives; until the first result it shows that it is querying. |
| `void renderizarConfigProyecto()` | Draws the Configure project view: on the left the list of sections (Create, Projects with their count, Import) and the Back button, on the right the active section, and then the rename and delete modals. |
| `void renderizarSeccionCrearProyecto()` | Draws the Create project section: cards to choose 2D or 3D, name and location fields with a folder picker, validation (valid and unique name, non-empty location and free folder) and the button that records location, name and intent `Crear` in the model; below it lists the recent projects. |
| `void renderizarSeccionProyectos()` | Draws the full list of available projects with `renderizarListaProyectos`. |
| `void renderizarListaProyectos(const std::vector<std::string> & proyectos,Localizacion::Texto titulo,Localizacion::Texto textoVacio,const char * idCaja,bool hastaAbajo)` | Draws a box with the project list (or the empty text): a click selects them with intent `Abrir`, a double click also requests closing the menu, and the context menu allows opening, renaming, removing from the list or deleting. |
| `void renderizarModalesProyectos()` | Opens and draws the rename and delete project modals; on confirmation records in the model the rename (original and new name) or the deletion. |
| `void renderizarSeccionImportar()` | Draws the Import project section box and its contents. |
| `void renderizarContenidoImportar()` | Draws the import view: buttons to choose a folder or `.fnep` file, the previous result, the source analysis, the link or copy mode, name and location with validation, and the button that records the request in the model. |
| `MenuView(MenuModel * model,StartMenuPresenter * presenter,GLFWwindow * window)` | Constructs the "Menu" ImGui window without a title bar, fixed and without docking, storing non-owning pointers to the model, the presenter and the GLFW window. |
| `void setIconosGUI(IconosGUI * iconos)` | Assigns the icon provider (non-owning) used by the screens. |
| `void initGUI() override` | Opens the window in full screen with a background derived from the active theme and pushes a font 1.3 times larger than the editor's. |
| `void contentGUI() override` | Draws the screen corresponding to the model's active view (Main, Options or Configure project). |
| `void endGUI() override` | Pops the font, closes the ImGui window and pops the rounding style. |
| `void printGUI() override` | If the model is visible, runs `initGUI`, `contentGUI` and `endGUI`; otherwise, draws nothing. |

### [`GUI/MenusGUI/MenuViewDetalle.h`](../../FunshiEngineGL/src/GUI/MenusGUI/MenuViewDetalle.h)

#### Free and internal functions

| Function | Description |
|---|---|
| `std::string etiqueta(const MenuModel * model,Texto texto)` | Returns the translated text followed by `##` and the text's internal name, so that the widget's ImGui ID does not change when the language changes. |

### [`GUI/MenusGUI/MenuViewOpciones.cpp`](../../FunshiEngineGL/src/GUI/MenusGUI/MenuViewOpciones.cpp)

#### `struct MenuView::renderizarOpciones::MapaImGuiTecla`

Local pair of `renderizarOpciones` that associates an `ImGuiKey` with the key name used in the shortcuts; it forms the table of keys that can be captured.

### [`GUI/MenusGUI/MenuViewOpcionesColores.cpp`](../../FunshiEngineGL/src/GUI/MenusGUI/MenuViewOpcionesColores.cpp)

#### `struct (anonymous)::FilaRol`

Description of an interface color row: theme role, associated ImGui color, label text and whether it supports transparency.

#### `struct (anonymous)::EstadoTemas`

State that persists across frames for the saved themes section: name and path buffers, last message, whether it is an error, and the loaded list of themes.

#### Free and internal functions

| Function | Description |
|---|---|
| `bool filaColor(const MenuModel * model,const char * id,Texto rotulo,ColorOpcional & c,const ImVec4 & vigente,Texto sinPersonalizar,bool conAlfa)` | Draws the row of an optional color: label, indication that it follows the theme, picker (starting from the current color) and a Reset button if it is custom. Returns `true` if the color changed. |
| `void avisoContraste(ImGuiCol texto)` | Shows a warning if the contrast between the given text color and the window background is below the minimum of `AparienciaUtil`. |
| `ImVec4 aVec(const float c[3])` | Converts a three-component RGB color into an opaque `ImVec4`. |
| `EstadoTemas & estadoTemas()` | Returns the single static instance of `EstadoTemas`. |

### [`GUI/MenusGUI/MenuViewProyectos.cpp`](../../FunshiEngineGL/src/GUI/MenusGUI/MenuViewProyectos.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `bool filaLista(const char * id,ImTextureID icono,const char * texto,const char * extra,bool elegida,bool habilitada=true)` | Draws a selectable row with icon, text and a secondary value on the right; returns `true` if it was clicked and is enabled. |
| `ImU32 conAlfa(ImVec4 c,float alfa)` | Returns the color with the transparency replaced by `alfa`, converted to `ImU32`. |
| `ImU32 mezclar(const ImVec4 & a,const ImVec4 & b,float t,float alfa=1.0f)` | Linearly interpolates between two colors according to `t` and returns the result with transparency `alfa` as `ImU32`. |
| `void dibujarEscena2D(bool elegida)` | Draws in the upper half of the last item an illustration of a 2D scene (platforms, character, collectible and X/Y axes), highlighted if the card is selected. |
| `void dibujarEscena3D(bool elegida)` | Draws in the upper half of the last item an illustration of a 3D scene (perspective grid, mountains, block, character with shadow and X/Y/Z axes), highlighted if the card is selected. |

### [`GUI/MenusGUI/MenuViewProyectosOpciones.cpp`](../../FunshiEngineGL/src/GUI/MenusGUI/MenuViewProyectosOpciones.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `ImVec4 colorEstadoToolchain(EstadoToolchain e)` | Returns the color associated with a toolchain's status: success for `Listo`, amber for `Incompleto` and error for `NoInstalado`. |
| `void dibujarTarjetaToolchain(const EstadoSistemaToolchain & st,GestorToolchains & gestor,const GestorToolchains::EstadoTarea & tareaPropia,std::uint64_t espacioLibreMB,std::uint64_t espacioReservadoMB,bool espacioConocido,bool & pedirReescaneo,int & logAbiertoId,std::string & contenidoLogAbierto)` | Draws a toolchain's card: title, status, description and license, paths and components, buttons to install, update, verify or cancel its download, progress bar and log viewer with reload, clear and copy actions. |

### [`GUI/MenusGUI/StartMenuPresenter.h`](../../FunshiEngineGL/src/GUI/MenusGUI/StartMenuPresenter.h)

#### `class StartMenuPresenter`

Intermediary between `MenuModel` and the rest of the engine: reports whether the menu is open, manages a consume-once close request and synchronizes the project name from outside. It does not draw anything.

| Function | Description |
|---|---|
| `explicit StartMenuPresenter(MenuModel * modelo)` | Stores the non-owning pointer to the model, with no pending close request. |
| `bool MenuEstaActivo() const` | Returns `true` if the model is visible. |
| `void PedirCierre()` | Flags a menu close request. |
| `bool DebeCerrar()` | If there is a close request it consumes it, closes the menu in the model if it was visible, and returns `true`; if there is no request it returns `false`. |
| `void NotificarNombreProyecto(const std::string & nombre)` | Sets in the model the project name received from outside the menu. |
| `const MenuModel * GetModel() const` | Returns a constant pointer to the model. |

### [`GUI/MenusGUI/TextosImportar.h`](../../FunshiEngineGL/src/GUI/MenusGUI/TextosImportar.h)

#### Free and internal functions

| Function | Description |
|---|---|
| `inline Localizacion::Texto textoProblemaImportar(ImportarProyecto::Problema problema)` | Returns the `Localizacion::Texto` explaining each `ImportarProyecto::Problema` (nonexistent, not a project, already in projects, invalid or repeated name, copy error); `Ninguno` gives the project-imported text. |

## GUI/ModsGUI

Editor windows that host the panels registered by loaded mods. The engine creates and opens each window and inside it invokes the draw callback the mod provided, keeping the collection synchronized with `RegistroPanelesMods`.

### [`GUI/ModsGUI/PanelModInterface.h`](../../FunshiEngineGL/src/GUI/ModsGUI/PanelModInterface.h)

#### `class PanelModInterface`

Editor window, derived from `GeneralUserInterface`, that wraps a panel registered by a mod. The engine opens the window with the visible title and a unique persistence key, and inside it invokes the mod's draw callback.

| Function | Description |
|---|---|
| `PanelModInterface(const std::string & nombreVentana,const std::string & titulo)` | Constructs the wrapper with the window key `nombreVentana` (used as the ImGui and persistence ID) and the visible title, initially closed. |
| `void printGUI() override` | Looks up the panel in `RegistroPanelesMods`, takes its open state from there, opens the ImGui window `titulo##clave` with the editor style, draws the content and returns the resulting state to the registry (for example, if it was closed with the X). Does nothing if the panel is not registered. |
| `void contentGUI() override` | Builds a `ContextoMod` with the engine's ImGui context, the available area and the time delta, marks the owner mod as the running mod in the registry and invokes its draw callback, then restores the previous running mod. |
| `const std::string & getTitulo() const` | Returns the visible title of the panel's window. |

### [`GUI/ModsGUI/PanelesModsInterface.h`](../../FunshiEngineGL/src/GUI/ModsGUI/PanelesModsInterface.h)

#### `class PanelesModsInterface`

Collection of `PanelModInterface` windows for the panels registered by mods. It is synchronized every frame with `RegistroPanelesMods`, creating wrappers for new panels and removing those of unloaded mods.

| Function | Description |
|---|---|
| `PanelesModsInterface()` | Constructs the collection and immediately synchronizes it with the panel registry. |
| `void printGUI()` | Synchronizes the collection with the registry and draws each panel. |
| `std::vector<std::pair<std::string,std::string>> etiquetas() const` | Returns, for the windows menu, the (window key, visible title) pairs of all registered panels. |
| `bool mismasEtiquetas(const std::vector<std::pair<std::string,std::string>> & etiquetas) const` | Returns `true` if `etiquetas` holds the same (window key, visible title) pairs, in the same order, as the registered panels, without building the list. |
| `void sincronizar()` | Removes the wrappers whose panel is not in `RegistroPanelesMods` and creates a `PanelModInterface` for each registered panel that does not have one yet. |

## GUI/Navegacion

Visual navigation aids for the editor view. Draws with ImGui the camera information produced by the input module, such as the orbit radius while the user orbits with the editor hidden.

### [`GUI/Navegacion/SidebarOrbitaGUI.h`](../../FunshiEngineGL/src/GUI/Navegacion/SidebarOrbitaGUI.h)

#### `class SidebarOrbitaGUI`

ImGui overlay that shows the current camera orbit radius as a filled vertical bar with its minimum and maximum values. Reads an `EstadoOrbita` produced by the input module and stores no state of its own.

| Function | Description |
|---|---|
| `void dibujar(const EstadoOrbita & estado)` | If the orbit is active, draws in the top-left corner an undecorated ImGui window with the localized title, a vertical bar filled according to `progreso` and the current radius with the minimum and maximum limits. Without an active orbit it draws nothing. |
| `static float progreso(float radio,float radioMinimo,float radioMaximo)` | Returns the normalized position of `radio` between `radioMinimo` and `radioMaximo`, clamped to [0, 1]; returns 0 if the range is null or inverted. |

## GUI/ObjetosGUI

The editor's inspector and the edit panels for each component type. `SettingsObjectInterface` shows the selected object with its components in collapsible boxes, and each `SettingsComponent` derived class draws its component's fields with ImGui and applies the changes through undoable commands; includes project file pickers, multi-editing and painting tools for terrain and tilemap.

### [`GUI/ObjetosGUI/Animador2D/SettingsAnimador2D.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Animador2D/SettingsAnimador2D.h)

#### `class SettingsAnimador2D`

Inspector panel for `Animador2D`: links the `.animgraph.json` state diagram, shows the current state or the loading error, and publishes an event to open the object in the Animations tab. Requires a `SpriteRenderer` on the object.

| Function | Description |
|---|---|
| `explicit SettingsAnimador2D(GameObject * objeto)` | Constructs the panel for the given object and registers `Animador2D` as the edited component type. |
| `void showDataComponent() override` | If the object has a `SpriteRenderer`, draws the state diagram field (saved relative to the assets root, applying the current frame and marking the object as modified), the current state or the graph error, and a button that publishes `AbrirEnAnimaciones` on the editor bus; without a `SpriteRenderer` it only shows a warning. |
| `Component * getComponent() override` | Returns the `Animador2D` component the panel edits: the one set by the Inspector or, if there is none, the object's first one of that type. |

### [`GUI/ObjetosGUI/Animador2D/SettingsAnimador2D.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Animador2D/SettingsAnimador2D.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `bool esGrafoJson(const std::string & ruta)` | Returns `true` if the path is not empty and its extension is `.json`, case-insensitively. |

### [`GUI/ObjetosGUI/ArrastreComponente.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/ArrastreComponente.h)

#### `struct ArrastreComponente::Payload`

ImGui payload (`COMPONENT_DRAG`) for dragging a component from the Inspector: the source panel (to reorder within the Inspector), the id of the source object, the component (to clone it onto another object in the hierarchy) and the display name.

### [`GUI/ObjetosGUI/Audio/SettingsAudioSource.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Audio/SettingsAudioSource.h)

#### `class SettingsAudioSource`

Inspector panel for `AudioSource`: audio file assignable by dragging or through a picker, volume, spatial sound, loop, autoplay, and play and stop buttons that use the injected `AudioEngine`.

| Function | Description |
|---|---|
| `void asignarClip(const std::string & ruta)` | Assigns the audio path to the component through an undoable command; ignores the path if it is equal to the current one or if it is not an audio format (wav, ogg, mp3, flac), reporting it on `stderr`. An empty path removes the audio. |
| `explicit SettingsAudioSource(GameObject * gameObject)` | Constructs the panel for the given object and registers `AudioSource` as the edited component type. |
| `void setAudioEngine(AudioEngine * motor)` | Assigns the audio engine used to preview playback. |
| `void showDataComponent() override` | Draws the audio file field (with drop support and project picker), volume, spatial, loop and autoplay checkboxes, the Play/Stop button and another that stops all engine sounds; shares the Inspector's engine with the component if it has none and disables the buttons without an engine. |
| `Component * getComponent() override` | Returns the `AudioSource` component the panel edits: the one set by the Inspector or, if there is none, the object's first one of that type. |

### [`GUI/ObjetosGUI/Audio/SettingsMusica.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Audio/SettingsMusica.h)

#### `class SettingsMusica`

Inspector panel for `Musica`: ordered list of tracks with controls to move up, move down and remove, a field to add tracks, volume, fade duration, playlist repeat, autoplay, and play and stop buttons.

| Function | Description |
|---|---|
| `explicit SettingsMusica(GameObject * gameObject)` | Constructs the panel for the given object and registers `Musica` as the edited component type. |
| `void setAudioEngine(AudioEngine * motor)` | Assigns the audio engine used to enable the playback buttons. |
| `void showDataComponent() override` | Draws each track with number, icon and name and its move and remove buttons, the field to add a track (audio formats only, by drop or picker), volume, fade, repeat and autoplay, and the Play and Stop buttons, disabled without an engine or without tracks. |
| `Component * getComponent() override` | Returns the `Musica` component the panel edits: the one set by the Inspector or, if there is none, the object's first one of that type. |

### [`GUI/ObjetosGUI/Audio/SettingsMusica.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Audio/SettingsMusica.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `std::string nombreArchivo(const std::string & ruta)` | Returns the part of `ruta` that follows the last `/` or `\` separator, or the whole path if it has no separators. |

### [`GUI/ObjetosGUI/CambioPanel.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/CambioPanel.h)

#### Free and internal functions

| Function | Description |
|---|---|
| `void ejecutar(EditorController * editor,std::string descripcion,std::function<void ()> hacer,std::function<void ()> deshacer)` | Executes a panel change as an undoable command in the editor's `GestorComandos`; if there is neither an editor nor a manager, it only applies `hacer`. |
| `std::function<Component * ()> localizador(EditorController * editor,GameObject * objeto,Component * componente,std::function<Component * (GameObject *)> tipoDe)` | Returns a function that, when invoked, looks up the object again by its id in the editor's scene and returns the same component if it is still on it or, otherwise, the one returned by `tipoDe`; returns `nullptr` if the object does not exist in the scene. |

### [`GUI/ObjetosGUI/CambioPanel.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/CambioPanel.cpp)

#### `class CambioPanel::(anonymous)::ComandoFuncion`

`IComando` implementation that executes and undoes through two arbitrary functions and returns a fixed description; it is used by `CambioPanel::ejecutar`.

| Function | Description |
|---|---|
| `ComandoFuncion(std::string descripcion,std::function<void ()> hacer,std::function<void ()> deshacer)` | Constructs the command with its description and the do and undo functions. |
| `void ejecutar() override` | Invokes the do function, if any. |
| `void deshacer() override` | Invokes the undo function, if any. |
| `std::string descripcion() const override` | Returns the command's description. |

#### Free and internal functions

| Function | Description |
|---|---|
| `bool tieneComponente(GameObject * objeto,Component * componente)` | Returns `true` if the component is in the object's component list. |

### [`GUI/ObjetosGUI/Camera/SettingsCamera.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Camera/SettingsCamera.h)

#### `class SettingsCamera`

Inspector panel for `CameraComponent`: projection, orthographic zoom, field of view, clipping planes, foreground (viewmodel) parameters, speed and preview. In 2D projects it hides the projection and the perspective fields.

| Function | Description |
|---|---|
| `explicit SettingsCamera(GameObject * gameObject)` | Constructs the panel for the given object and registers `CameraComponent` as the edited component type. |
| `void setDimension(DimensionProyecto dimension)` | Sets the project dimension, which determines whether the perspective fields are hidden. |
| `void showDataComponent() override` | Draws the camera fields: in 3D, projection, field of view and foreground near plane and FOV; the orthographic zoom if the projection is orthographic; near and far planes, speed and preview checkbox. |
| `Component * getComponent() override` | Returns the `CameraComponent` component the panel edits: the one set by the Inspector or, if there is none, the object's first one of that type. |

### [`GUI/ObjetosGUI/Colliders/SettingsColliderCapsula.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Colliders/SettingsColliderCapsula.h)

#### `class SettingsColliderCapsula`

Inspector panel for `CapsuleCollider`: visual collider controls, capsule radius, height and axis with undo history, and the panel of its local transformation.

| Function | Description |
|---|---|
| `explicit SettingsColliderCapsula(GameObject * objeto)` | Constructs the panel taking the object's first `CapsuleCollider` and creates a `SettingsTransform` for the collider's local transformation. |
| `~SettingsColliderCapsula()` | Releases the panel's internal `SettingsTransform`. |
| `void setEditor(EditorController * editor)` | Assigns the `EditorController` used to rebuild the object's rigid body. |
| `void showDataComponent() override` | Draws the collider's visual controls and the radius and height fields, which update the capsule live and record a single command on release, and the axis selector, which records the change immediately; below it shows its local transform. |
| `void alFijarObjetivo() override` | If the set target component is a `CapsuleCollider`, takes it as the collider edited by the panel. |
| `Component * getComponent() override` | Returns the `CapsuleCollider` the panel edits. |
| `Forma formaActual() const` | Returns the current shape (radius, height and axis) of the edited capsule. |
| `void fijarAhora(const Forma & forma)` | Applies the shape to the capsule and rebuilds its collision without recording history. |
| `void registrar(const Forma & nueva,const Forma & anterior)` | Executes, as an undoable command, the change from shape `anterior` to `nueva`, relocating the capsule on apply and rebuilding its collision. |

#### `struct SettingsColliderCapsula::Forma`

Complete capsule shape (radius, height and axis) that is applied, undone and redone as a unit.

| Function | Description |
|---|---|
| `bool operator ==(const Forma & o) const` | Returns `true` if radius, height and axis match. |
| `bool operator !=(const Forma & o) const` | Returns `true` if the shapes differ in radius, height or axis. |

### [`GUI/ObjetosGUI/Colliders/SettingsColliderCapsula.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Colliders/SettingsColliderCapsula.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `void reconstruir(EditorController * ed,CapsuleCollider * c)` | Rebuilds the capsule's collision: if there is an editor and the owner has a `RigidBody`, recreates the body with `refreshRigidBody`; otherwise, invalidates the collision shape. |
| `void aplicarForma(CapsuleCollider * c,const SettingsColliderCapsula::Forma & f)` | Assigns the shape's radius, height and axis to the capsule. |

### [`GUI/ObjetosGUI/Colliders/SettingsColliderCubo.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Colliders/SettingsColliderCubo.h)

#### `class SettingsColliderCubo`

Inspector panel for `CubeCollider`: visual collider controls, radius with undo history, and the panel of its local transformation.

| Function | Description |
|---|---|
| `void aplicarRadio(float nuevo,float anterior)` | Records as an undoable command the radius change of the `CubeCollider` from `anterior` to `nuevo`, rebuilding the object's rigid body with the editor or, without an editor, invalidating the collision shape. |
| `explicit SettingsColliderCubo(GameObject * objeto)` | Constructs the panel taking the object's first `CubeCollider` and creates a `SettingsTransform` for the collider's local transformation. |
| `~SettingsColliderCubo()` | Releases the panel's internal `SettingsTransform`. |
| `void setEditor(EditorController * editor)` | Assigns the `EditorController` used to rebuild the object's rigid body. |
| `void showDataComponent() override` | Draws the collider's visual controls and the radius field, which updates the `CubeCollider` live during dragging (rebuilding its shape) and records a single command on release, restoring the value if it is not valid; below it shows its local transform panel. |
| `void alFijarObjetivo() override` | If the set target component is a `CubeCollider`, takes it as the collider edited by the panel. |
| `Component * getComponent() override` | Returns the `CubeCollider` the panel edits. |

### [`GUI/ObjetosGUI/Colliders/SettingsColliderEsfera.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Colliders/SettingsColliderEsfera.h)

#### `class SettingsColliderEsfera`

Inspector panel for `EsfereCollider`: visual collider controls, radius with undo history, and the panel of its local transformation.

| Function | Description |
|---|---|
| `void aplicarRadio(float nuevo,float anterior)` | Records as an undoable command the radius change of the `EsfereCollider` from `anterior` to `nuevo`, rebuilding the object's rigid body with the editor or, without an editor, invalidating the collision shape. |
| `explicit SettingsColliderEsfera(GameObject * objeto)` | Constructs the panel taking the object's first `EsfereCollider` and creates a `SettingsTransform` for the collider's local transformation. |
| `~SettingsColliderEsfera()` | Releases the panel's internal `SettingsTransform`. |
| `void setEditor(EditorController * editor)` | Assigns the `EditorController` used to rebuild the object's rigid body. |
| `void showDataComponent() override` | Draws the collider's visual controls and the radius field, which updates the `EsfereCollider` live during dragging (rebuilding its shape) and records a single command on release, restoring the value if it is not valid; below it shows its local transform panel. |
| `void alFijarObjetivo() override` | If the set target component is an `EsfereCollider`, takes it as the collider edited by the panel. |
| `Component * getComponent() override` | Returns the `EsfereCollider` the panel edits. |

### [`GUI/ObjetosGUI/Colliders/SettingsColliderMalla.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Colliders/SettingsColliderMalla.h)

#### `class SettingsColliderMalla`

Inspector panel for `MallaCollider`: visual collider controls, concave mode (static only), radius with undo history, and the panel of its local transformation.

| Function | Description |
|---|---|
| `void aplicarRadio(float nuevo,float anterior)` | Records as an undoable command the radius change of the `MallaCollider` from `anterior` to `nuevo`, rebuilding the object's rigid body with the editor or, without an editor, invalidating the collision shape. |
| `void aplicarConcava(bool nuevo,bool anterior)` | Records as an undoable command the change of the `MallaCollider` concave mode, recreating the rigid body if the owner has a `RigidBody` or invalidating the collision shape otherwise. |
| `explicit SettingsColliderMalla(GameObject * objeto)` | Constructs the panel taking the object's first `MallaCollider` and creates a `SettingsTransform` for the collider's local transformation. |
| `~SettingsColliderMalla()` | Releases the panel's internal `SettingsTransform`. |
| `void setEditor(EditorController * editor)` | Assigns the `EditorController` used to rebuild the object's rigid body. |
| `void showDataComponent() override` | Draws the collider's visual controls, the concave mesh checkbox and the radius field, which updates the `MallaCollider` live during dragging (rebuilding its shape) and records a single command on release, restoring the value if it is not valid; below it shows its local transform panel. |
| `void alFijarObjetivo() override` | If the set target component is a `MallaCollider`, takes it as the collider edited by the panel. |
| `Component * getComponent() override` | Returns the `MallaCollider` the panel edits. |

### [`GUI/ObjetosGUI/Colliders/SettingsColliderTerreno.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Colliders/SettingsColliderTerreno.h)

#### `class SettingsColliderTerreno`

Inspector panel for `TerrenoCollider`: visual collider controls, information about the blocks of the terrain's physics shape, a button to reload the collision, and the panel of its local transformation.

| Function | Description |
|---|---|
| `explicit SettingsColliderTerreno(GameObject * objeto)` | Constructs the panel taking the object's first `TerrenoCollider` and creates a `SettingsTransform` for the collider's local transformation. |
| `void setEditor(EditorController * editor)` | Assigns the `EditorController` used to rebuild the object's rigid body. |
| `void showDataComponent() override` | Draws the collider's visual controls, a help text with the number of heightfield, mesh and empty blocks of the shape, the button that rebuilds the collision (with `refreshRigidBody` or by invalidating the shape) and the local transform. |
| `void alFijarObjetivo() override` | If the set target component is a `TerrenoCollider`, takes it as the collider edited by the panel. |
| `Component * getComponent() override` | Returns the `TerrenoCollider` the panel edits. |
| `~SettingsColliderTerreno()` | Releases the panel's internal `SettingsTransform`. |

### [`GUI/ObjetosGUI/Colliders/SettingsColliderTilemap.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Colliders/SettingsColliderTilemap.h)

#### `class SettingsColliderTilemap`

Inspector panel for `TilemapCollider`: visual collider controls, explanatory text, a button to rebuild the collision from the current tiles, and the panel of its local transformation.

| Function | Description |
|---|---|
| `explicit SettingsColliderTilemap(GameObject * objeto)` | Constructs the panel taking the object's first `TilemapCollider` and creates a `SettingsTransform` for the collider's local transformation. |
| `~SettingsColliderTilemap()` | Releases the panel's internal `SettingsTransform`. |
| `void setEditor(EditorController * editor)` | Assigns the `EditorController` used to rebuild the object's rigid body. |
| `void showDataComponent() override` | Draws the collider's visual controls, an explanatory text, the button that rebuilds the collision from the tiles (with `refreshRigidBody` or by invalidating the shape) with its tooltip, and the local transform. |
| `void alFijarObjetivo() override` | If the set target component is a `TilemapCollider`, takes it as the collider edited by the panel. |
| `Component * getComponent() override` | Returns the `TilemapCollider` the panel edits. |

### [`GUI/ObjetosGUI/Colliders/SettingsColliderVisual.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Colliders/SettingsColliderVisual.h)

#### Free and internal functions

| Function | Description |
|---|---|
| `inline void dibujar(Collider * collider)` | Draws the common visual controls of a collider: scene visibility checkbox, custom color checkbox and, if active, the RGBA color picker. |

### [`GUI/ObjetosGUI/Color/SettingsColor.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Color/SettingsColor.h)

#### `class SettingsColor`

Inspector panel for the `Color` component: edits the object's auxiliary color and applies it.

| Function | Description |
|---|---|
| `explicit SettingsColor(GameObject * gameObject)` | Constructs the panel for the given object and registers `Color` as the edited component type. |
| `void showDataComponent() override` | Draws the object's auxiliary color picker and applies it with `setColor` every frame. |
| `Component * getComponent() override` | Returns the `Color` component the panel edits: the one set by the Inspector or, if there is none, the object's first one of that type. |

### [`GUI/ObjetosGUI/Efectos/SettingsEfectoPantalla.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Efectos/SettingsEfectoPantalla.h)

#### `class SettingsEfectoPantalla`

Inspector panel for `EfectoPantalla`: effect shader, camera or zone mode (shape, size and blend distance), camera, intensity, order, priority, fades, preview in the editor, and the parameters derived from the fragment shader's uniforms. Each adjustment is recorded as an undo step.

| Function | Description |
|---|---|
| `SettingsEfectoPantalla(GameObject * objeto,EditorController * editor)` | Constructs the panel for the given object, registers `EfectoPantalla` as the edited type, and stores the editor used for undo and for listing cameras. |
| `void showDataComponent() override` | Draws all the effect's fields over its data; when it detects a change it stores the previous state and, when no control remains active, records it as a single undo command. |
| `Component * getComponent() override` | Returns the `EfectoPantalla` component the panel edits: the one set by the Inspector or, if there is none, the object's first one of that type. |
| `void releerUniforms(const std::string & ruta)` | Rereads the fragment and reflects its uniforms only if the file path or modification date changed; if it cannot be read, leaves the list empty and marks the read as failed. |
| `bool editarCamara(funshi::escena::EfectoPantalla & d)` | Draws the combo with the active camera and the scene objects that have a `CameraComponent`, warning if the saved camera does not exist. Returns `true` if the selection changed. |
| `bool editarParametros(funshi::escena::EfectoPantalla & d)` | Synchronizes the parameters with the shader uniforms (or shows an error if it cannot be read) and draws a section with one field per parameter according to its type: float, vector, color or image. Returns `true` if anything changed. |
| `void registrarCambio(EfectoPantalla & efecto)` | Records, as an undoable command, the change from the data saved before the change to the effect's current data, relocating the component on apply. |

### [`GUI/ObjetosGUI/Efectos/SettingsEfectoPantalla.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Efectos/SettingsEfectoPantalla.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `bool esImagen(const std::string & ruta)` | Indicates whether the extension of `ruta` is `.png`, `.jpg`, `.jpeg`, `.bmp` or `.tga`. |

### [`GUI/ObjetosGUI/Escena/SettingsPropiedadesEscena.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Escena/SettingsPropiedadesEscena.h)

#### `class SettingsPropiedadesEscena`

Inspector panel for the root's `PropiedadesEscena`: in 3D, ambient light and fog; in 2D, its own background color; in both, gravity. Each complete drag is recorded as a single undoable change.

| Function | Description |
|---|---|
| `SettingsPropiedadesEscena(GameObject * raiz,EditorController * editor,DimensionProyecto dimension)` | Constructs the panel for the scene root with the editor and the project dimension, and registers `PropiedadesEscena` as the edited type. |
| `void showDataComponent() override` | Draws the property fields according to the dimension and, when no controls remain active, executes an `AjustarPropiedadesEscenaComando` with the previous and current state. |
| `Component * getComponent() override` | Returns the `PropiedadesEscena` component the panel edits: the one set by the Inspector or, if there is none, the object's first one of that type. |

### [`GUI/ObjetosGUI/Grid/SettingsGrid.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Grid/SettingsGrid.h)

#### `class SettingsGrid`

Inspector panel for `Grid`: visibility and color of the infinite grid, with a note about its fixed density.

| Function | Description |
|---|---|
| `explicit SettingsGrid(GameObject * gameObject)` | Constructs the panel for the given object and registers `Grid` as the edited component type. |
| `void showDataComponent() override` | Draws the visibility checkbox and the grid's color picker and an informational note. |
| `Component * getComponent() override` | Returns the `Grid` component the panel edits: the one set by the Inspector or, if there is none, the object's first one of that type. |

### [`GUI/ObjetosGUI/Interface/SettingsInterface.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Interface/SettingsInterface.h)

#### `class SettingsInterface`

Inspector panel for `InterfaceComponent`: HTML file of the interface, anchor, offset, automatic or fixed size and Z order, with the active checkbox in the header and a drag source for assigning the interface to a script field.

| Function | Description |
|---|---|
| `explicit SettingsInterface(GameObject * gameObject)` | Constructs the panel for the given object and registers `InterfaceComponent` as the edited component type. |
| `void showDataComponent() override` | Draws the `.html` file field, the anchor, the offset, the automatic or manual size, the Z value and a button that acts as a `COMPONENTE_INTERFAZ` drag source with the object's name. |
| `bool tieneActivoEnCabecera() override` | Returns `true` if the object has an `InterfaceComponent`. |
| `bool activoEnCabecera() override` | Returns `true` if the `InterfaceComponent` exists and is active. |
| `void fijarActivoEnCabecera(bool activo) override` | Enables or disables the edited `InterfaceComponent`. |
| `Component * getComponent() override` | Returns the `InterfaceComponent` component the panel edits: the one set by the Inspector or, if there is none, the object's first one of that type. |

### [`GUI/ObjetosGUI/Interface/SettingsInterface.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Interface/SettingsInterface.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `bool esHtml(const std::string & ruta)` | Returns `true` if the path ends in `.html`, case-insensitively. |

### [`GUI/ObjetosGUI/Interfaz/SettingsCanvasUI.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Interfaz/SettingsCanvasUI.h)

#### `class SettingsComponenteUI`

Base template of the panels for the Canvas UI components: registers type `C`, returns its component and delegates drawing to the virtual method `dibujar(C&)` that each derived class implements.

| Function | Description |
|---|---|
| `virtual void dibujar(C & componente) = 0` | Pure virtual method that draws the fields of the received UI component. |
| `explicit SettingsComponenteUI(GameObject * objeto)` | Constructs the panel for the given object and registers type `C` as the edited component. |
| `Component * getComponent() override` | Returns the component of type `C` the panel edits. |
| `void showDataComponent() override` | If the component of type `C` exists, draws it with `dibujar`. |

#### `class SettingsCanvas`

Inspector panel for `Canvas`: render mode (screen, camera or world), camera and plane distance, pixels per unit, order, scaling mode with a fixed factor or reference resolution and blend, and a drag source for assigning it to scripts.

| Function | Description |
|---|---|
| `SettingsCanvas(GameObject * objeto,EditorController * editor)` | Constructs the `Canvas` panel and stores the editor, used to offer the scene cameras (may be `nullptr`). |
| `void dibujar(Canvas & canvas) override` | Draws the `COMPONENTE_INTERFAZ` drag source, the drawing mode with its specific fields (camera and distance, or pixels per unit), the order and the scaling, clamping each value to its range. |
| `void editarCamara(funshi::escena::Canvas & datos)` | Draws the combo with the active camera and the scene cameras by name, notifying the edit on change and warning if the saved camera does not exist. |

#### `class SettingsRectTransformUI`

Inspector panel for `RectTransformUI`: anchor and pivot presets, position, size, minimum and maximum anchors, and pivot.

| Function | Description |
|---|---|
| `void dibujar(RectTransformUI & rect) override` | Warns if the object is not in a `Canvas`, draws the preset combo (nine positions or stretch) that rewrites anchors and pivot, and the position, size, anchor and pivot fields clamped to `[0, 1]`. |

#### `class SettingsImagenUI`

Inspector panel for `ImagenUI`: texture, color and mouse blocking.

| Function | Description |
|---|---|
| `void dibujar(ImagenUI & imagen) override` | Shows the element's warnings and draws the image field, the RGBA color and the mouse-blocking checkbox. |

#### `class SettingsPanelUI`

Inspector panel for `PanelUI`: color and mouse blocking.

| Function | Description |
|---|---|
| `void dibujar(PanelUI & panel) override` | Shows the element's warnings and draws the RGBA color and the mouse-blocking checkbox. |

#### `class SettingsTextoUI`

Inspector panel for `TextoUI`: text, font size, color, alignment and line wrapping.

| Function | Description |
|---|---|
| `void dibujar(TextoUI & texto) override` | Shows the element's warnings and draws the multi-line text, the font size (clamped to 4..512), the color, the alignment and the line wrapping checkbox. |

#### `class SettingsBotonUI`

Inspector panel for `BotonUI`: interactivity and normal, hover and pressed colors.

| Function | Description |
|---|---|
| `void dibujar(BotonUI & boton) override` | Shows the element's warnings and draws the interactive checkbox, the three state colors and a help note. |

#### `class SettingsGrupoUI`

Inspector panel for `GrupoUI`: group alpha, interactivity and mouse blocking.

| Function | Description |
|---|---|
| `void dibujar(GrupoUI & grupo) override` | Draws the group's alpha slider (clamped to 0..1) and the interactive and mouse-blocking checkboxes. |

#### `class SettingsDeslizadorUI`

Inspector panel for `DeslizadorUI`: interactivity, minimum, maximum, value, step, and background, fill and knob colors.

| Function | Description |
|---|---|
| `void dibujar(DeslizadorUI & deslizador) override` | Shows the element's warnings and draws interactive, minimum and maximum (with the maximum never lower than the minimum), value clamped to the range, non-negative step and the three colors. |

#### `class SettingsCasillaUI`

Inspector panel for `CasillaUI`: checked state, interactivity, text, font size, and background, check mark and text colors.

| Function | Description |
|---|---|
| `void dibujar(CasillaUI & casilla) override` | Shows the element's warnings and draws the checked and interactive checkboxes, the text, the clamped font size and the background, check mark and text colors. |

#### `class SettingsDesplegableUI`

Inspector panel for `DesplegableUI`: interactivity, options, selected index, font size, and background, list, highlight and text colors.

| Function | Description |
|---|---|
| `void dibujar(DesplegableUI & desplegable) override` | Shows the element's warnings and draws interactive, the options as multi-line text (one per line, without empty lines), the selected index clamped to the options, the font size and the four colors. |

### [`GUI/ObjetosGUI/Interfaz/SettingsCanvasUI.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Interfaz/SettingsCanvasUI.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `void avisosElemento(GameObject * objeto)` | Shows warnings if the object is not inside a `Canvas` or does not have a `RectTransformUI`. |
| `bool campoComboByte(const char * etiqueta,std::uint8_t & valor,const Texto * opciones,int cantidad)` | Draws a combo with up to 8 translated options over a one-byte value. Returns `true` if the selection changed. |
| `void campoFraccion2(const char * etiqueta,float * v)` | Draws a two-component field and clamps both values to the range `[0, 1]` when they are edited. |

### [`GUI/ObjetosGUI/Interfaz/SettingsInterfazGrafica.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Interfaz/SettingsInterfazGrafica.h)

#### `class SettingsInterfazGrafica`

Inspector panel for `InterfazGrafica`: Z order, list of Native, Web and Kotlin layers for adding, ordering, enabling and configuring, and editing of the selected layer and of the shared key-value state, with the active checkbox in the header.

| Function | Description |
|---|---|
| `explicit SettingsInterfazGrafica(GameObject * gameObject)` | Constructs the panel for the given object and registers `InterfazGrafica` as the edited component type. |
| `void showDataComponent() override` | Draws the Z order, the layers section with its actions and buttons to add layers, the selected layer section (native canvas widgets, HTML file and web size, or Kotlin script, class and reload) and the shared state section. |
| `bool tieneActivoEnCabecera() override` | Returns `true` if the object has an `InterfazGrafica`. |
| `bool activoEnCabecera() override` | Returns `true` if the `InterfazGrafica` exists and is active. |
| `void fijarActivoEnCabecera(bool activo) override` | Enables or disables the edited `InterfazGrafica`. |
| `Component * getComponent() override` | Returns the `InterfazGrafica` component the panel edits: the one set by the Inspector or, if there is none, the object's first one of that type. |

### [`GUI/ObjetosGUI/Interfaz/SettingsInterfazGrafica.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Interfaz/SettingsInterfazGrafica.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `bool terminaEn(const std::string & ruta,const char * extension)` | Returns `true` if the path's extension, in lowercase, is equal to `extension`. |
| `bool editarTexto(const char * etiqueta,std::string & valor,char * buffer,std::size_t tamano)` | Draws a text field over a string using the given buffer. Returns `true` and updates `valor` if it was edited. |
| `int filaCapa(CapaInterfaz & capa,bool seleccionada,bool primera,bool ultima)` | Draws a layer's row with an active checkbox, a selectable name with type, id and z, and move up, move down and remove buttons. Returns 0 if it was selected, 1 move up, 2 move down, 3 remove or -1 if there was no action. |

### [`GUI/ObjetosGUI/Light/SettingsLight.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Light/SettingsLight.h)

#### `class SettingsLight`

Inspector panel for `Light`: light type, diffuse, ambient and specular colors, cutoff angle for spot lights, and attenuation for non-directional lights.

| Function | Description |
|---|---|
| `explicit SettingsLight(GameObject * gameObject)` | Constructs the panel for the given object and registers `Light` as the edited component type. |
| `void showDataComponent() override` | Draws the light type, the three colors, the cutoff angle if it is a spot and, if it is not directional, a section with the constant, linear and quadratic attenuations. |
| `Component * getComponent() override` | Returns the `Light` component the panel edits: the one set by the Inspector or, if there is none, the object's first one of that type. |

### [`GUI/ObjetosGUI/Material/EditorMaterialGUI.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Material/EditorMaterialGUI.h)

#### Free and internal functions

| Function | Description |
|---|---|
| `bool dibujarEditorMaterial(Material & material,int & presetAplicado,IPreviewMaterial * preview=nullptr,const std::string & clave=std::string (),const EntornoPanel * entorno=nullptr)` | Draws a material's editor: preset, diffuse, ambient, specular and emission colors, shininess, double-sidedness, opacity, transparency mode with cutoff threshold, the four texture maps and custom shaders; with `preview` available it invalidates and re-renders the sample sphere of `clave` and shows it. Returns `true` if the material changed. |

### [`GUI/ObjetosGUI/Material/SettingsMaterial.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Material/SettingsMaterial.h)

#### `class SettingsMaterial`

Inspector panel for `Material`: delegates to `dibujarEditorMaterial` with an optional preview identified by the object id.

| Function | Description |
|---|---|
| `SettingsMaterial(GameObject * gameObject,IPreviewMaterial * preview=nullptr)` | Constructs the panel for the given object with the optional preview and registers `Material` as the edited type. |
| `~SettingsMaterial()` | Destructor; does not release resources of its own. |
| `void showDataComponent() override` | Draws the object's material editor with preview key `material:<id>`. |
| `Component * getComponent() override` | Returns the `Material` component the panel edits: the one set by the Inspector or, if there is none, the object's first one of that type. |

### [`GUI/ObjetosGUI/Materiales/SettingsMateriales.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Materiales/SettingsMateriales.h)

#### `class SettingsMateriales`

Inspector panel for `Materiales`, the per-region materials of the mesh: synchronizes the regions with the submeshes of the `Model`, allows adding and removing regions, and edits the material of each one with `dibujarEditorMaterial`.

| Function | Description |
|---|---|
| `SettingsMateriales(GameObject * gameObject,EditorController * editor,IPreviewMaterial * preview=nullptr)` | Constructs the panel with the object, the editor (to obtain the mesh from the `AssetManager`) and the optional preview, and registers `Materiales` as the edited type. |
| `~SettingsMateriales()` | Destructor; does not release resources of its own. |
| `void showDataComponent() override` | Draws a note, the button that synchronizes the regions with the material names of the model's submeshes, the field to add a new region with its result message, and one section per region with its material editor and the button to remove it. |
| `Component * getComponent() override` | Returns the `Materiales` component the panel edits: the one set by the Inspector or, if there is none, the object's first one of that type. |

### [`GUI/ObjetosGUI/Model/SettingsModel.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Model/SettingsModel.h)

#### `class SettingsModel`

Inspector panel for `Model`: mesh assignable by dragging or through the project picker, draw layer, render priority, impostor mode and the bounding box extents, with undoable changes.

| Function | Description |
|---|---|
| `void asignarRuta(const std::string & ruta)` | Assigns the mesh path to the `Model` as an undoable command; ignores it if it is equal to the current one or if Assimp cannot read its format, reporting it on `stderr`. |
| `explicit SettingsModel(GameObject * objeto)` | Constructs the panel taking the object's first `Model` and registers it as the edited type. |
| `void showDataComponent() override` | Draws the mesh field (with drop support and a picker filtered by Assimp formats), the draw layer, the render priority and the impostor mode as undoable commands, and the dimensions and center of the bounding box if available. |
| `void alFijarObjetivo() override` | If the set target component is a `Model`, takes it as the model edited by the panel. |
| `Component * getComponent() override` | Returns the `Model` the panel edits. |

### [`GUI/ObjetosGUI/Particulas/SettingsAnimadorEsqueletico.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Particulas/SettingsAnimadorEsqueletico.h)

#### `class SettingsAnimadorEsqueletico`

Inspector panel for `AnimadorEsqueletico`: playback, loop, speed, blending duration, root motion, hidden bones, active clip, state diagram and access to the Animations tab.

| Function | Description |
|---|---|
| `explicit SettingsAnimadorEsqueletico(GameObject * gameObject)` | Constructs the panel for the given object and registers `AnimadorEsqueletico` as the edited component type. |
| `void showDataComponent() override` | Draws the playback controls and the hidden bones; if the object's `Model` has a skeleton with clips, offers a clip combo (with bone, clip and time data) and otherwise a free text field. Includes reset, the state diagram with its state or error and the button that publishes `AbrirEnAnimaciones`; marks the object as modified when something changes. |
| `Component * getComponent() override` | Returns the `AnimadorEsqueletico` component the panel edits: the one set by the Inspector or, if there is none, the object's first one of that type. |

### [`GUI/ObjetosGUI/Particulas/SettingsAnimadorEsqueletico.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Particulas/SettingsAnimadorEsqueletico.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `bool esGrafoJson(const std::string & ruta)` | Indicates whether `ruta` is not empty and has the `.json` extension (case-insensitive), which is the format of the animation state graph. |

### [`GUI/ObjetosGUI/Particulas/SettingsAnimadorTransform.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Particulas/SettingsAnimadorTransform.h)

#### `class SettingsAnimadorTransform`

Inspector panel for `AnimadorTransform`: playback, loop, speed, `.anim.json` clip with its time and restart, state diagram and access to the Animations tab.

| Function | Description |
|---|---|
| `explicit SettingsAnimadorTransform(GameObject * gameObject)` | Constructs the panel for the given object and registers `AnimadorTransform` as the edited component type. |
| `void showDataComponent() override` | Draws the playback controls, the clip field (by drop or picker, saved as relative), the clip information with the editable time and reset (applying the pose to the object) or its error, the state diagram and the button that publishes `AbrirEnAnimaciones`. |
| `Component * getComponent() override` | Returns the `AnimadorTransform` component the panel edits: the one set by the Inspector or, if there is none, the object's first one of that type. |

### [`GUI/ObjetosGUI/Particulas/SettingsAnimadorTransform.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Particulas/SettingsAnimadorTransform.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `bool esClipJson(const char * ruta)` | Returns `true` if the path is neither null nor empty and its extension is `.json`, case-insensitively. |

### [`GUI/ObjetosGUI/Particulas/SettingsEmisorParticulas.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Particulas/SettingsEmisorParticulas.h)

#### `class SettingsEmisorParticulas`

Inspector panel for `EmisorParticulas`: active, particles per second, lifetime, speed and size ranges, color, direction, spread, gravity, drag, rotation, JSON effect profile and particle texture.

| Function | Description |
|---|---|
| `explicit SettingsEmisorParticulas(GameObject * gameObject)` | Constructs the panel for the given object and registers `EmisorParticulas` as the edited component type. |
| `void showDataComponent() override` | Draws the emitter parameters over `ParametrosEmisor`, the effect profile field with its error or loaded name, and the particle texture field. |
| `Component * getComponent() override` | Returns the `EmisorParticulas` component the panel edits: the one set by the Inspector or, if there is none, the object's first one of that type. |

### [`GUI/ObjetosGUI/Particulas/SettingsEmisorParticulas.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Particulas/SettingsEmisorParticulas.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `bool esPerfilJson(const std::string & ruta)` | Returns `true` if the path's extension is `.json`, case-insensitively. |

### [`GUI/ObjetosGUI/Particulas/SettingsSocketHueso.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Particulas/SettingsSocketHueso.h)

#### `class SettingsSocketHueso`

Inspector panel for `SocketHueso`: enablement and name of the bone it is attached to.

| Function | Description |
|---|---|
| `explicit SettingsSocketHueso(GameObject * gameObject)` | Constructs the panel for the given object and registers `SocketHueso` as the edited component type. |
| `void showDataComponent() override` | Draws the active checkbox and the bone name text field. |
| `Component * getComponent() override` | Returns the `SocketHueso` component the panel edits: the one set by the Inspector or, if there is none, the object's first one of that type. |

### [`GUI/ObjetosGUI/RigidBody/SettingsRigidBody.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/RigidBody/SettingsRigidBody.h)

#### `class SettingsRigidBody`

Inspector panel for `RigidBody`: mass, gravity and its scale, friction, sensor, collision layer, CCD mode, ability to sleep, and locking of position and rotation axes, with the active checkbox in the header.

| Function | Description |
|---|---|
| `explicit SettingsRigidBody(GameObject * objeto)` | Constructs the panel taking the object's first `RigidBody` and registers it as the edited type. |
| `void setEditor(EditorController * editor)` | Assigns the `EditorController` used to rebuild the body when it changes from static to dynamic or vice versa. |
| `void showDataComponent() override` | Draws the rigid body fields; if the mass crosses between 0 (static) and a positive value, rebuilds the body with `refreshRigidBody`. |
| `bool tieneActivoEnCabecera() override` | Returns `true` if the panel has a `RigidBody`. |
| `bool activoEnCabecera() override` | Returns `true` if the `RigidBody` exists and is active. |
| `void fijarActivoEnCabecera(bool activo) override` | Enables or disables the edited `RigidBody`. |
| `void alFijarObjetivo() override` | If the set target component is a `RigidBody`, takes it as the body edited by the panel. |
| `Component * getComponent() override` | Returns the `RigidBody` the panel edits. |

### [`GUI/ObjetosGUI/Script/SettingsScript.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Script/SettingsScript.h)

#### `class SettingsScript`

Inspector panel for `Script`: renaming of the component, script source (`.cpp`, `.java`, `.rs` or `.kt`) with recompilation, and editing of the reflected serialized fields (scalars, references, lists and groups).

| Function | Description |
|---|---|
| `explicit SettingsScript(Script * script)` | Constructs the panel for the given `Script` and registers it as the edited type. |
| `void iniciarEdicionNombre()` | Copies the component's current name to the edit buffer and activates rename mode. |
| `bool estaEditandoNombre() const` | Returns `true` if the panel is in rename mode. |
| `void showDataComponent() override` | Draws the rename field if active, the script source field (when dropped or chosen it sets the path and defers loading to the next frame), recompilation by double-click or button, and an editor for each reflected field according to its type, writing the changes to the live instance. |
| `void alFijarObjetivo() override` | If the set target component is a `Script`, takes it as the script edited by the panel. |
| `Component * getComponent() override` | Returns the `Script` the panel edits. |

### [`GUI/ObjetosGUI/Script/SettingsScriptCampos.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Script/SettingsScriptCampos.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `bool campoReferencia(std::string & nombre,const char * vacio,const char * ayuda)` | Draws an unlabeled reference field with the stored name or the empty text and a menu for removing it. Returns `true` if an existing reference was removed. |

### [`GUI/ObjetosGUI/Script/SettingsScriptDetalle.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Script/SettingsScriptDetalle.h)

#### Free and internal functions

| Function | Description |
|---|---|
| `bool editarReferenciaObjeto(std::string & nombre)` | Draws an object reference field that accepts objects dragged from the hierarchy (`ENTITY_NODE`) and stores their name. Returns `true` if the reference changed. |
| `bool editarReferenciaComponente(std::string & nombre,const std::string & tipo)` | Draws a component reference field that accepts the `COMPONENTE_INTERFAZ` drag when `tipo` is `InterfaceComponent` or `Canvas`, storing the name of the owner object. Returns `true` if it changed. |
| `bool editarScalar(ReflejoScripts::ValorCampo & valor,const ReflejoScripts::DefCampo * def=nullptr)` | Draws, without a label, the widget of a reflected value according to its type: integer, float or double (slider if `def` has a range), boolean, text, vector 3 or object reference. Returns `true` if it modified `valor`. |
| `bool etiquetaElemento(int indice)` | Draws in the label column a list element's index and a button to remove it, leaving the cursor in the value column. Returns `true` if remove was pressed. |

### [`GUI/ObjetosGUI/Script/SettingsScriptGUI.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Script/SettingsScriptGUI.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `bool esFuenteScript(const std::string & ruta)` | Returns `true` if the path's extension is `.cpp`, `.java`, `.rs` or `.kt`. |
| `template<typename T,typename Editar> bool editarLista(const std::string & nombre,std::vector<T> & lista,const T & nuevo,Editar editar)` | Draws a list of a serialized field as a section with its count, one row per element edited with `editar` and a button to remove it, and a button to append `nuevo` at the end. Returns `true` if the list changed. |
| `bool editarGrupo(const std::vector<ReflejoScripts::DefCampo> & subcampos,std::vector<ReflejoScripts::ValorCampo> & valores)` | Draws one row per subfield of the group with its name and its value edited with `editarScalar`. Returns `true` if any value changed. |

### [`GUI/ObjetosGUI/SelectorArchivoProyecto.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/SelectorArchivoProyecto.h)

#### `class SelectorArchivoProyecto`

Popup that lists the project files that pass a filter (up to `kMaximo`), with icon, relative path and search box, and returns the chosen path. It is used from the asset fields of the Inspector panels.

| Function | Description |
|---|---|
| `void abrir(const EntornoPanel & entorno,const Filtro & filtro)` | Recursively traverses the project folder collecting up to `kMaximo` files that pass the filter, sorts them by relative path, computes the position and width of the popup below the current field, and opens it. |
| `bool dibujar(const EntornoPanel & entorno,const std::string & actual,const Textos & textos,std::string & elegida)` | Draws the popup if it is open, with a search box, an optional "none" row and the filtered entries with their icon, highlighting the current one. Returns `true` on the frame in which a row is chosen, leaving in `elegida` the absolute path or an empty string. |
| `static std::string extension(const std::string & ruta)` | Returns the path's extension in lowercase and including the dot. |

#### `struct SelectorArchivoProyecto::Textos`

Texts of the picker popup: search box hint, message when there are no files, and optional label of the "none" row for clearing the path.

#### `struct SelectorArchivoProyecto::Entrada`

File listed by the picker: absolute path and path relative to the project folder.

#### `struct CampoArchivo`

Configuration of an Inspector file row: label, text shown when there is no file, and whether the list offers the row for clearing it.

#### Free and internal functions

| Function | Description |
|---|---|
| `bool campoArchivo(const EntornoPanel * entorno,const CampoArchivo & campo,const std::string & actual,const SelectorArchivoProyecto::Filtro & filtro,std::string & nueva)` | Draws a file row with icon and name, which accepts files dropped from the explorer (`ARCHIVO_PATH`) and opens a shared picker with the choose button; ignores paths that do not pass the filter. Returns `true` if the resulting path in `nueva` differs from `actual`. |

### [`GUI/ObjetosGUI/SelectorArchivoProyecto.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/SelectorArchivoProyecto.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `std::string minusculas(std::string texto)` | Returns a copy of the text converted to lowercase. |

### [`GUI/ObjetosGUI/SettingsComponent.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/SettingsComponent.h)

#### `struct EntornoPanel`

Data that the Inspector hands to each panel before drawing it: the `EditorController`, the inspected `GameObject`, the icon manager and the project's `FileManager`.

#### `class SettingsComponent`

Abstract base class of the Inspector panels that edit a component. Stores the type name, the target component, the editor and the panel environment; each derived class implements `showDataComponent` to draw its fields and `getComponent` to return the edited component.

| Function | Description |
|---|---|
| `SettingsComponent() = default` | Default constructor. |
| `explicit SettingsComponent(const std::string & tipo)` | Constructs the panel storing the name of the component type it edits. |
| `virtual ~SettingsComponent() = default` | Default virtual destructor. |
| `virtual void showDataComponent() = 0` | Pure virtual method that draws the component's fields with ImGui. |
| `virtual Component * getComponent() = 0` | Pure virtual method that returns the component the panel edits. |
| `virtual bool retieneFoco() const` | Indicates whether, while the panel is expanded, the object keeps the selection when the scene is clicked. The base implementation returns `false`. |
| `virtual void alFijarObjetivo()` | Virtual hook invoked when the target component is set; the base implementation does nothing. |
| `const std::string & getTipoComponente() const` | Returns the name of the component type that the panel edits. |
| `void fijarObjetivo(Component * componente)` | Sets the concrete component the panel edits and invokes `alFijarObjetivo`. |
| `Component * componenteDelPanel()` | Returns the fixed target component or, if there is none, the one returned by `getComponent`. |
| `void setMostrarVisualesDepuracion(bool mostrar)` | Enables or disables the display of the panel's debug helpers. |
| `void fijarEditor(EditorController * editor)` | Assigns the panel's `EditorController`, also in its environment. |
| `void fijarContexto(const EntornoPanel & contexto)` | Copies the panel's environment and takes the editor from it. |
| `void setEditorEventBus(EditorEventBus * bus)` | Assigns the editor's internal event bus (non-owning pointer). |
| `virtual bool tieneActivoEnCabecera()` | Indicates whether the component has an active flag that the Inspector shows as a checkbox in the box header. The base implementation returns `false`. |
| `virtual bool activoEnCabecera()` | Returns the value of the header's active flag. The base implementation returns `true`. |
| `virtual void fijarActivoEnCabecera(bool)` | Changes the header's active flag. The base implementation does nothing. |

### [`GUI/ObjetosGUI/SettingsObjectInterface.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/SettingsObjectInterface.h)

#### `class SettingsObjectInterface`

Inspector window of the editor, derived from `GeneralUserInterface`. Shows the name, id and tag of the selected object and one `SettingsComponent` panel per component (created according to `CatalogoComponentes`), with a per-component menu, dragging, adding and removing components, file dropping, and editing replicated across several selected objects; it reconciles itself with scene events.

| Function | Description |
|---|---|
| `std::vector<GameObject * > otrosSeleccionados() const` | Returns the other objects selected in the editor, without the inspected one or the root; empty if the inspected one is the root or is not part of the selection. |
| `void dibujarCabeceraMultiple(std::size_t cantidad)` | Draws the Inspector header for multiple selection: object icon, number of selected objects and a help text. |
| `void cerrarEdicionMultiple()` | Closes the replicated edit: obtains the replication command over the other objects (marking them as modified and refreshing their rigid body) and groups it with the commands pushed by the main panel during the edit into a single undo step. |
| `void agregarEnSeleccion(const DescriptorComponente & descriptor,const std::vector<GameObject * > & objetos)` | Adds the descriptor's component to each object that supports it, through a `ComandoAgrupado` of `AgregarComponenteComando` executed in the command manager. |
| `void quitarEnSeleccion(const std::string & clave,const std::vector<GameObject * > & objetos)` | Removes from each object the component identified by the key, if it matches the first of its type, through a `ComandoAgrupado` of `QuitarComponenteComando`. |
| `void desvincular()` | Releases all component panels and leaves the Inspector without an object or a synchronized tag. |
| `void reconciliarComponentes()` | On a component addition or removal, increments the reconciliation counter, deletes the orphan panels and creates the missing ones, keeping the current ones. |
| `void purgarSettingsHuerfanos()` | Removes the panels whose component is not in the object's live list or whose type does not match the expected one; if the object has no components, removes all of them. |
| `void crearSettingsFaltantes()` | Walks the `CatalogoComponentes` descriptors in order and creates a panel for each component of the object that does not have one yet (at the root, only those in `soloRaiz`), setting its target and the editor bus; updates the counter of created panels. |
| `bool tieneSettingsPara(Component * componente)` | Returns `true` if any existing panel edits that component. |
| `SettingsObjectInterface(GameObject * object,bool stateGUI)` | Constructs the `Settings` window with the given visibility, creates the list of panels and loads those of the object if it has components. |
| `~SettingsObjectInterface()` | Cancels the scene event bus subscription, releases the panels and the list that contains them. |
| `void setEditor(EditorController * editor)` | Assigns the `EditorController` and, if an object is already being inspected, creates the missing panels. |
| `DimensionProyecto dimensionProyecto() const` | Returns the current project dimension (2D or 3D) by querying the injected provider, or the stored value (3D) if there is no provider. |
| `void setDimensionProvider(std::function<DimensionProyecto ()> provider)` | Assigns the function that reports the project dimension, used to filter the components offered. |
| `void setMostrarVisualesDepuracion(bool mostrar)` | Enables or disables the display of debug helpers. |
| `void setAudioEngine(AudioEngine * motor)` | Assigns the audio engine used by the audio panels for previews (may be `nullptr`). |
| `void setEventBus(EventBus * bus)` | Changes the scene event bus: cancels the previous subscription and subscribes to the new one in order to unbind when the inspected object is deleted or the scene is cleared, and to reconcile the panels when the component structure changes outside the draw pass. |
| `void setEditorEventBus(EditorEventBus * bus)` | Assigns the editor's internal event bus that is passed to the panels. |
| `void setResolutorIconos(IResolutorIconos * resolutor)` | Assigns the component icon resolver; with `nullptr` the components are listed without an icon. |
| `void setIconosGUI(IconosGUI * iconos)` | Assigns the file and object icon manager. |
| `void setArchivos(const FileManager * archivos)` | Assigns the project's `FileManager`, used to choose assets from the panels. |
| `void setPreviewMaterial(IPreviewMaterial * preview)` | Assigns the material preview shown by the material panels (may be `nullptr`). |
| `void loadComponents()` | Removes orphan panels and creates the missing ones for the inspected object, without counting as a reconciliation. |
| `size_t reconstruccionesSettings() const` | Returns the number of reconciliations triggered by component additions or removals. |
| `size_t settingsCreados() const` | Returns the accumulated total of component panels created. |
| `SettingsComponent * settingsEnIndice(size_t indice)` | Returns the panel at the given position, or `nullptr` if it is out of range. |
| `void setTargetObject(GameObject * newObject)` | Changes the inspected object without recreating the window: releases the panels and loads those of the new object; with `nullptr` it unbinds. Does nothing if it is the same object. |
| `virtual GameObject * getObjectInInspector()` | Returns the inspected object, or `nullptr` if there is none. |
| `void initGUI() override` | Applies the Inspector style, opens the ImGui window with its title and flags and pushes the object's pointer as ID. |
| `void contentGUI() override` | Draws the Inspector content: header with name, id and tag (or the multiple-selection header), one box per component with icon, active checkbox, menu (rename, copy, paste, move, delete) and its panel, component and file dragging, and the add-component menu filtered by the catalog. Finally applies the deferred operations and the replicated edit. |
| `void endGUI() override` | Pops the object's ID, closes the ImGui window and restores the style. |
| `void printGUI() override` | If the window is visible, runs `initGUI`, `contentGUI` and `endGUI`. |

### [`GUI/ObjetosGUI/Skybox/SelectorArchivoCubemap.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Skybox/SelectorArchivoCubemap.h)

#### `struct SelectorArchivoCubemap::Dimensiones`

Width and height in pixels of a cubemap face; values of 0 indicate that it could not be measured.

#### Free and internal functions

| Function | Description |
|---|---|
| `inline bool esImagenCubemap(const std::string & ruta)` | Returns `true` if the path has an image extension supported as a cubemap face: png, jpg, jpeg, tga, bmp, psd or hdr. |
| `inline int carasSinAsignar(const std::string rutas[kCaras])` | Returns how many of the six face paths are empty. |
| `inline int caraConDimensionDistinta(const Dimensiones d[kCaras])` | Returns the index of the first measured face whose size differs from that of the +X face, or -1 if they all match or the +X face could not be measured. |

### [`GUI/ObjetosGUI/Skybox/SettingsSkybox.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Skybox/SettingsSkybox.h)

#### `class SettingsSkybox`

Inspector panel for `Skybox`: visibility and the six cubemap faces, with warnings for unassigned faces or faces of different size, and a button to go to the scene properties.

| Function | Description |
|---|---|
| `void sondearDimensiones(const std::string rutas[SelectorArchivoCubemap::kCaras])` | Measures with `StbImageLoader` only the faces whose path changed since the last measurement, leaving empty or unreadable ones at zero. |
| `explicit SettingsSkybox(GameObject * gameObject,EditorController * editor=nullptr)` | Constructs the panel for the given object with the optional editor and registers `Skybox` as the edited type. |
| `void showDataComponent() override` | Draws the visibility and one image field per face (+X to -Z), warns how many faces are missing or which one has a different size than +X, and offers a button that selects the scene root. |
| `Component * getComponent() override` | Returns the `Skybox` component the panel edits: the one set by the Inspector or, if there is none, the object's first one of that type. |

### [`GUI/ObjetosGUI/Skybox/SettingsSkybox.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Skybox/SettingsSkybox.cpp)

#### `struct SettingsSkybox::showDataComponent::Cara`

Local structure of `SettingsSkybox::showDataComponent` that associates each cubemap face with its text and the pointers to its `Skybox` getter and setter.

### [`GUI/ObjetosGUI/Sombras/SettingsSombras.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Sombras/SettingsSombras.h)

#### `class SettingsSombras`

Inspector panel for `Sombras`: shadow casting, map resolution, bias, strength and radius (directional light) or distance (spot and point lights).

| Function | Description |
|---|---|
| `explicit SettingsSombras(GameObject * gameObject)` | Constructs the panel for the given object and registers `Sombras` as the edited component type. |
| `void showDataComponent() override` | Draws the cast shadow checkbox, the resolution (256 to 4096), the bias and the strength; depending on the type of the object's `Light`, the area radius if directional or the distance otherwise. |
| `Component * getComponent() override` | Returns the `Sombras` component the panel edits: the one set by the Inspector or, if there is none, the object's first one of that type. |

### [`GUI/ObjetosGUI/Sprite/SettingsSpriteRenderer.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Sprite/SettingsSpriteRenderer.h)

#### `class SettingsSpriteRenderer`

Inspector panel for `SpriteRenderer`: texture assignable by dragging or through a picker, access to the Sprites tab, pixel filter, size in world units, RGBA tint and UV region.

| Function | Description |
|---|---|
| `void asignarTextura(const std::string & ruta)` | Assigns the texture to the sprite as an undoable command; ignores it if it is equal to the current one or if the image dimensions cannot be read. An empty path removes the texture. |
| `explicit SettingsSpriteRenderer(GameObject * objeto)` | Constructs the panel for the given object and registers `SpriteRenderer` as the edited component type. |
| `void showDataComponent() override` | Draws the texture field (with drop support and image picker), the button that publishes `AbrirEnEditorSprites`, the nearest filter checkbox (marking the object as modified), the size, the tint and the UV region with its help. |
| `Component * getComponent() override` | Returns the `SpriteRenderer` component the panel edits: the one set by the Inspector or, if there is none, the object's first one of that type. |

### [`GUI/ObjetosGUI/Terreno/SettingsTerreno.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Terreno/SettingsTerreno.h)

#### `class SettingsTerreno`

Inspector panel for `Terreno`: `.ftern` data file, resolution change, procedural or flat generation, dimensions, detail distance, blend contrast, paint layers, and the in-scene editing brushes.

| Function | Description |
|---|---|
| `SettingsTerreno(GameObject * objeto,EditorController * editor)` | Constructs the panel for the given object with the editor (used for commands, brushes and collision rebuilding) and registers `Terreno` as the edited type. |
| `Component * getComponent() override` | Returns the `Terreno` component the panel edits: the one set by the Inspector or, if there is none, the object's first one of that type. |
| `void showDataComponent() override` | Draws the data and generation sections and, if the terrain has data, the brushes, the measurements and the layers; at the end it shows the last message as a note or as an error. |
| `void dibujarDatos(Terreno & terreno)` | Draws the `.ftern` file field (loading it when chosen), the vertex selector and its count, the last error and the save or reload buttons when there are unsaved changes. |
| `void dibujarVertices(Terreno & terreno)` | Draws the combo to change the vertices per side with warnings about loss of detail or memory and, on apply, resamples the terrain and executes a `ResolucionTerrenoComando` with the previous and new data. |
| `void dibujarGenerar(Terreno & terreno)` | Draws the generation section (type, resolution, size, seed with randomize and plane level) and, when Generate or Create plane is pressed, creates the data at the target path, reporting the result or the error. |
| `void dibujarMedidas(Terreno & terreno)` | Draws the terrain size, which is applied on releasing the control, and the detail distance and blend contrast fields. |
| `void dibujarCapas(Terreno & terreno)` | Draws one section per layer with name, color, texture, size, normal map and its strength, anti-tiling and remove, plus the add layer button; adding or removing is recorded as a `CapasTerrenoComando` and adjusts the brush's layer. |
| `void dibujarPinceles(Terreno & terreno)` | Marks the panel as open in `HerramientaTerreno` and draws the brush grid (none, raise, lower, flatten, smooth, paint, hole, cover) with radius, strength, hardness, height and the list of layers to paint according to the mode. |
| `std::string rutaDestino(const Terreno & terreno) const` | Returns the terrain's current data path or, if it has none, `<raíz de assets>/Terrenos/<objeto>.ftern` with a numeric suffix if it already exists. Returns an empty string if there is no assets root. |
| `void datosReemplazados()` | Rebuilds the object's rigid body with `refreshRigidBody` so that the collision uses the new terrain data. |

### [`GUI/ObjetosGUI/Terreno/SettingsTerreno.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Terreno/SettingsTerreno.cpp)

#### `struct (anonymous)::OpcionPreset`

Option of the terrain type combo: identifier of the generation preset in `FunshiEngineAssets` and translatable text that is displayed.

#### Free and internal functions

| Function | Description |
|---|---|
| `void textoRol(TemaEditor::RolColor rol,const char * texto)` | Shows the text as a selectable multiline field with the given role's color (error or warning). |
| `bool comboResolucion(const char * etiqueta,int & indice)` | Draws a combo with the available terrain resolutions (33 to 4097 vertices per side). Returns `true` if the selected index changed. |
| `bool esFtern(const std::string & ruta)` | Returns `true` if the path's extension is exactly `.ftern`. |
| `bool esImagen(const std::string & ruta)` | Indicates whether `TiposArchivo::clasificar` recognizes `ruta` as an image. |
| `std::string nombreArchivo(const char * nombreObjeto)` | Returns a file name from the object's name (or `Terreno` if it is empty), replacing with `_` the characters that the file system rejects. |

### [`GUI/ObjetosGUI/Terreno/SettingsTerrenoPinceles.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Terreno/SettingsTerrenoPinceles.cpp)

#### `struct (anonymous)::BotonPincel`

Button of the terrain brush grid: text, whether it selects a brush or releases it, and the associated brush mode.

#### Free and internal functions

| Function | Description |
|---|---|
| `bool filaDeslizador(const char * texto,float * valor,float minimo,float maximo,ImGuiSliderFlags banderas=0)` | Draws a row with a float slider at the full width of the value. Returns `true` if it changed. |

### [`GUI/ObjetosGUI/Tilemap/SettingsTilemap.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Tilemap/SettingsTilemap.h)

#### `class SettingsTilemap`

Inspector panel for `Tilemap`: assigns the tileset (from JSON or by generating it from an image), manages the layers, chooses the tool and the palette tile, and edits the per-tile collision. Retains the object's focus because painting is done with clicks in the scene through `HerramientaTilemap`.

| Function | Description |
|---|---|
| `SettingsTilemap(GameObject * objeto,EditorController * editor)` | Constructs the panel for the given object with the editor (which provides `HerramientaTilemap`) and registers `Tilemap` as the edited type. |
| `Component * getComponent() override` | Returns the `Tilemap` component the panel edits: the one set by the Inspector or, if there is none, the object's first one of that type. |
| `void showDataComponent() override` | Draws the tileset and the pending image; without a valid tileset it shows a note or the error. With a valid tileset it marks the panel as open in the tool and draws the layers, painting, palette and per-tile collision sections. |
| `bool retieneFoco() const override` | Returns `true`: while the panel is expanded, the object keeps the selection when the scene is clicked. |
| `void dibujarTileset(Tilemap * tilemap)` | Draws the tileset field: an image is held pending to generate the tileset (adjusting the tile size), a `.json` is validated before being assigned. Shows the dimensions of the valid tileset and a button to reload it and release the atlas. |
| `void dibujarImagenPendiente(Tilemap * tilemap)` | If there is a pending image, asks for the tile width and height and, on confirmation, writes the tileset JSON next to the image and assigns it; shows the error of the last operation if any. |
| `void dibujarCapas(Tilemap * tilemap,HerramientaTilemap * herramienta)` | Draws the layers as cards with visibility, collision and move up, move down and remove buttons, the control to add a layer of the given size and the properties of the active layer (name and its transformation with gizmo), synchronizing the layer with the tool. |
| `void dibujarHerramienta(Tilemap * tilemap,HerramientaTilemap & herramienta)` | Draws the mode selector (brush, eraser, fill, rectangle) and the brush state with buttons to pause or resume it, disabling the layer gizmo if it is active. |
| `void dibujarPaleta(Tilemap * tilemap,HerramientaTilemap * herramienta)` | Draws the atlas tile palette as image buttons (or numbered without an atlas), marking those with collision; when one is chosen it sets it in the tool, resumes painting and switches the eraser to the brush. |
| `void dibujarEditorColisionTile(Tilemap * tilemap,HerramientaTilemap * herramienta)` | Edits the collision of the chosen tile: type (no collision, box, rectangle or polygon), quarter-grid snapping and an interactive enlarged view to move the rectangle or the vertices; on change, stores it in the tileset and rebuilds the rigid body. |
| `void asegurarAtlas(Tilemap * tilemap)` | Loads the tileset image with stb_image as a backend texture if the path changed, freeing the previous one. |
| `void liberarAtlas()` | Destroys the atlas texture in the active backend and forgets its path. |
| `~SettingsTilemap()` | Releases the palette's atlas texture. |

### [`GUI/ObjetosGUI/Tilemap/SettingsTilemap.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Tilemap/SettingsTilemap.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `void textoError(const char * texto)` | Shows the text as a selectable multiline field with the theme's error color. |
| `bool esTilesetOImagen(const std::string & ruta)` | Returns `true` if the path is a `.json` or a file classified as an image. |

### [`GUI/ObjetosGUI/Tilemap/SettingsTilemapColision.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Tilemap/SettingsTilemapColision.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `float ajustarSnap(float v,bool snap)` | Clamps the value to `[0, 1]` and, if `snap` is enabled, rounds it to the nearest quarter. |
| `std::vector<PuntoColisionTile> poligonoPorDefecto()` | Returns the default collision polygon: the unit square with vertices `(0,0)`, `(1,0)`, `(1,1)` and `(0,1)`. |

### [`GUI/ObjetosGUI/Transform/RotacionEuler.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Transform/RotacionEuler.h)

#### Free and internal functions

| Function | Description |
|---|---|
| `glm::vec3 aEuler(float anguloGrados,const glm::vec3 & eje)` | Converts an angle-axis rotation (in degrees) to Euler angles in degrees with the `glm::eulerAngles` convention; a null axis or angle returns `(0, 0, 0)`. |
| `void desdeEuler(const glm::vec3 & eulerGrados,float & anguloGrados,glm::vec3 & eje)` | Converts Euler angles in degrees to an angle (degrees, between 0 and 180) and a normalized axis; without rotation it leaves angle 0 and the Z axis. |

### [`GUI/ObjetosGUI/Transform/RotacionEuler.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Transform/RotacionEuler.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `float limpiar(float v)` | Returns 0 if the absolute value is less than `1e-4`, and the value unchanged otherwise. |

### [`GUI/ObjetosGUI/Transform/SettingsTransform.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Transform/SettingsTransform.h)

#### `class SettingsTransform`

Inspector panel for `Transform`: position, rotation (Euler in 3D or Z only in 2D), scale, freeze children and active gizmo. Edits to the object's own transform are recorded as one `TransformComando` per drag and synchronized with physics.

| Function | Description |
|---|---|
| `~SettingsTransform() = default` | Default destructor; releases the current edit if there is one. |
| `bool editaElObjeto() const` | Returns `true` if there is an editor and the edited transform is the object's own (not that of a collider or offset), with an id greater than 0. |
| `void empezarEdicion()` | If it edits the object's transform and there is no edit in progress, creates a `TransformComando` that captures the current state as the previous one. |
| `void terminarEdicion()` | Completes the current edit with the transform's current state and executes it in the command manager. |
| `explicit SettingsTransform(Transform * componentTransform,GameObject * ownerObject=nullptr)` | Constructs the panel for the given `Transform` and its optional owning object, and registers `Transform` as the edited type. |
| `void setDimension(DimensionProyecto dimension)` | Sets the project dimension, which in 2D limits rotation to the Z axis. |
| `void showDataComponent() override` | Draws position, rotation and scale; each change preserves the children's global pose if they are frozen, synchronizes the `RigidBody` and opens or closes the undoable edit. Shows the rotation in Euler angles without recomputing it while it does not change externally, and the freeze children and active gizmo checkboxes. The fields edit local copies and the `Transform` is written only through its setters: position and scale are applied as soon as the field changes, before the undoable edit is opened, and rotation when the edit is applied. |
| `void alFijarObjetivo() override` | If the set target component is a `Transform`, takes it as the transform edited by the panel. |
| `Component * getComponent() override` | Returns the `Transform` the panel edits. |

## GUI/SceneGUI

Scene-related editor interfaces: the top menu bar with the toolbar, the simulation controls and the status bar (`SceneMenuBarInterface`), the hierarchy window (`SceneSelectedInterface`) with its reusable object tree (`SceneObjectTree`) and the submenu for creating user interface elements. Includes pure selection, icon and nesting rules for the tree that can be used without ImGui.

### [`GUI/SceneGUI/FilasJerarquia.h`](../../FunshiEngineGL/src/GUI/SceneGUI/FilasJerarquia.h)

#### `struct FilaJerarquia`

Hierarchy row decided before drawing: the object, the row of its parent in the same list (-1 if the parent is the root), the depth, whether it has children, whether it is open, whether the filter forces it open and whether it is the row being renamed.

#### Free and internal functions

| Function | Description |
|---|---|
| `void aplanarFilasJerarquia(ArbolEnlazado<GameObject * > * arbol,const std::set<int> & abiertos,const std::unordered_set<const GameObject * > * visibles,const std::unordered_set<const GameObject * > & conHijos,const GameObject * renombrando,std::vector<FilaJerarquia> & filas)` | Flattens in preorder the rows the hierarchy shows: the children of the root and, under each open row (because its id is in `abiertos` or forced by the filter), its children. With `visibles` (filter typed) only those objects are included; `nullptr` shows all. The row of `renombrando` is included even if the filter does not show it, and without its children; a node without an object is not included and neither are its children. |

### [`GUI/SceneGUI/FilasJerarquia.cpp`](../../FunshiEngineGL/src/GUI/SceneGUI/FilasJerarquia.cpp)

#### `struct (anonymous)::Aplanador`

Traversal of `aplanarFilasJerarquia`: holds the open nodes, the filter, the objects with children, the object being renamed and the row list being filled.

| Function | Description |
|---|---|
| `void visitar(TNodo<GameObject * > * nodo,int padre,int profundidad)` | Adds the node row with its parent and depth and, if it stays open, traverses its children; stops at the object being renamed and at those hidden by the filter. |

### [`GUI/SceneGUI/IconoObjeto.h`](../../FunshiEngineGL/src/GUI/SceneGUI/IconoObjeto.h)

#### Free and internal functions

| Function | Description |
|---|---|
| `inline const char * const * tiposRepresentativos(int * cantidad)` | Returns the static list of component type names that give an object its icon, ordered from most to least representative (camera, light, model, sprite, terrain, etc.), and writes its count into `cantidad` if not null. |
| `template<typename Tiene> std::string tipoParaIcono(Tiene && tiene)` | Returns the first type in `tiposRepresentativos` for which `tiene(tipo)` is true, or an empty string if the object has none. |

### [`GUI/SceneGUI/JerarquiaArbol.h`](../../FunshiEngineGL/src/GUI/SceneGUI/JerarquiaArbol.h)

#### Free and internal functions

| Function | Description |
|---|---|
| `inline bool esCandidatoADesanidar(const Entity * objeto,const Entity * raiz)` | Returns `true` if the object has a parent other than the root, that is, if moving it to the root changes its level in the hierarchy. |

### [`GUI/SceneGUI/MenuCrearInterfaz.h`](../../FunshiEngineGL/src/GUI/SceneGUI/MenuCrearInterfaz.h)

#### `enum MenuCrearInterfaz::ElementoUI`

Interface element created by the submenu: `Canvas`, `Panel`, `Imagen`, `Texto` or `Boton`.

#### Free and internal functions

| Function | Description |
|---|---|
| `void dibujar(EditorController * editor,SceneRegistry * escena,GameObject * padreExplicito=nullptr,bool usarPadreExplicito=false)` | Draws the Interface submenu inside an open popup and immediately creates the chosen element, under `padreExplicito` if `usarPadreExplicito` is true. |
| `bool dibujarDiferido(ElementoUI & outElemento)` | Draws the Interface submenu without modifying the scene. Returns `true` and writes the chosen element to `outElemento` if the user selected an option. |
| `GameObject * crear(EditorController * editor,SceneRegistry * escena,ElementoUI elemento,GameObject * padreExplicito=nullptr,bool usarPadreExplicito=false)` | Creates the element inside the selected object (or the explicit parent) if it is already in a `Canvas`; otherwise, also creates a `Canvas` that contains it. A button receives a child text. The whole creation is undone in one step; leaves the object selected and returns it, or `nullptr` on failure. |

### [`GUI/SceneGUI/MenuCrearInterfaz.cpp`](../../FunshiEngineGL/src/GUI/SceneGUI/MenuCrearInterfaz.cpp)

#### `struct MenuCrearInterfaz::dibujarDiferido::Opcion`

Local entry of the Interface submenu: the localized text and the `ElementoUI` it creates.

#### Free and internal functions

| Function | Description |
|---|---|
| `std::unique_ptr<GameObject> nuevoObjeto(SceneRegistry * escena,const std::string & nombre)` | Creates a simple object with the given name through `GameObjectFactory`, taking the scene's root to avoid repeated names. |
| `void agregarRect(GameObject & objeto,float ancho,float alto)` | Adds to the object a `RectTransformUI` with the given width and height. |
| `void agregarRectEstirado(GameObject & objeto)` | Adds to the object a `RectTransformUI` with anchors from 0 to 1 and size 0, which fills the parent's entire rectangle. |
| `void agregarTexto(GameObject & objeto,const std::string & texto)` | Adds to the object a `TextoUI` component with the given text. |
| `std::unique_ptr<GameObject> armar(SceneRegistry * escena,ElementoUI elemento)` | Builds, without inserting it into the scene, the object for the requested element: a `Canvas`, or a panel, image, text or button with its default-size `RectTransformUI` and its visual component. |
| `GameObject * crearConComando(EditorController * editor,SceneRegistry * escena,std::unique_ptr<GameObject> objeto,GameObject * padre)` | Inserts the object under `padre` by executing a `CrearObjetoComando` (undoable) and returns the object already present in the scene. |

### [`GUI/SceneGUI/SceneMenuBarInterface.h`](../../FunshiEngineGL/src/GUI/SceneGUI/SceneMenuBarInterface.h)

#### `class SceneMenuBarInterface`

Interface of the editor's fixed strips, derived from `GeneralUserInterface`: the main menu bar (File, Edit, Object, Windows, Gizmo, Android, Help), the toolbar (viewport mode, gizmo tool and space, simulation and workspaces) and the status bar with the latest diagnostic. Actions are carried out by editor callbacks and events; it also owns the export dialog.

| Function | Description |
|---|---|
| `void dibujarMenus()` | Draws the main menu bar (disabled in game mode) with the File (scenes, export and auxiliary windows), Edit, Object, Windows (including mod panels), Gizmo, Android and Help menus, and then the help modals. |
| `void dibujarHerramientas()` | Draws the fixed toolbar under the menu: viewport mode, gizmo tool and space (only in Scene and outside game mode), simulation buttons and workspace tabs; then draws the export dialog and destroys it when it closes. |
| `void dibujarBotonesSimulacion(float alto)` | Draws the simulation buttons centered: Game and Debug if there is no simulation, or Pause/Resume, Reset and End with the status text if there is one, and invokes the corresponding simulation action. |
| `void dibujarEspaciosTrabajo()` | Draws right-aligned the segmented group of workspaces (Scene, Animations, Sprites, Effects) and invokes the change callback when another is chosen. |
| `void dibujarBarraEstado()` | Draws the bottom status bar with the level and first line of the last diagnostic, the error and warning counts and the frames per second; clicking it opens the log in the Console. |
| `void abrirRegistro()` | Publishes the opening of the Console window, selects its Log tab and gives it focus. |
| `void dibujarMenuEditar()` | Draws the Edit menu with undo, redo, select all objects and delete selection, showing their shortcuts and enabling them according to the callbacks. |
| `void dibujarMenuObjeto()` | Draws the Object menu with the options to create a simple object and a camera. |
| `void dibujarMenuAyuda()` | Draws the Help menu and marks the keyboard shortcuts modal or the engine information modal to be opened. |
| `void dibujarVentanasAyuda()` | Opens and draws, outside the menu bar, the help modals: the editor shortcuts table grouped by category and the window with version, copyright and license. |
| `std::string textoAtajo(AccionEditor accion) const` | Returns the text of the key combination assigned to the action in the current shortcut map, or an empty string if there is no map or shortcut. |
| `ImTextureID icono(const char * ruta) const` | Returns the texture of the icon at the path relative to `GUI-Image`, or `ImTextureID_Invalid` if no icons are configured. |
| `void publicarVentana(const char * nombre,bool abierta)` | Publishes on the editor bus a `VentanaEstadoCambio` event to open or close the given window. |
| `SceneMenuBarInterface(bool stateGUI)` | Creates the `MenuBar` interface with the given visibility, with a menu bar and without title, collapsing or scrolling. |
| `void setActivador(bool * targetBool)` | Sets the pointer to the active-simulation indicator queried by the simulation buttons. |
| `void setPausa(bool * pausada)` | Sets the pointer to the paused-simulation indicator. |
| `void setModoJuego(bool * modoJuego)` | Sets the pointer to the play mode indicator, which disables menus and tools. |
| `bool * getActivador()` | Returns the pointer to the active simulation flag. |
| `void setAccionSimulacion(std::function<void (AccionSimulacion)> accion)` | Sets the callback that executes the simulation actions. |
| `void setIconosGUI(IconosGUI * iconos)` | Sets the interface's icon provider. |
| `void setGizmoGlobal(bool * target)` | Sets the pointer to the gizmo's global-space indicator; without it, the Gizmo menu and its selector are not shown. |
| `void setOperacionGizmo(std::function<OperacionGizmo ()> leer,std::function<void (OperacionGizmo)> fijar)` | Sets the functions to read and change the gizmo tool (move, rotate, scale). |
| `void setModoViewport(std::function<ModoViewport ()> leer,std::function<void (ModoViewport)> fijar)` | Sets the functions to read and change the viewport mode (selection or pan). |
| `void setMostrarRegistro(std::function<void ()> mostrar)` | Sets the function that selects the Console's Log tab. |
| `void setAccionesEditor(AccionesEditor acciones)` | Sets the callbacks of the Edit and Object menus. |
| `void setEditorEventBus(EditorEventBus * bus)` | Sets the editor event bus on which window changes are published. |
| `void setPanelEscenas(PanelEscenas * panel)` | Sets the scenes panel that the File menu uses to create and open scenes. |
| `void setDimensionProyecto(bool dosD)` | Indicates whether the open project is 2D. |
| `void setVentanas(const std::map<std::string,bool> & estados)` | Copies the open or closed state of each window shown by the Windows menu. |
| `bool actualizarVentana(const std::string & nombre,bool abierta)` | Changes the open or closed state of a window the menu already knows without rebuilding the map; returns `false` if the window is not in the map. |
| `void setPanelesMods(const std::vector<std::pair<std::string,std::string>> & paneles)` | Copies the list of panels contributed by mods (window key and visible label). |
| `const std::vector<std::pair<std::string,std::string>> & panelesMods() const noexcept` | Returns the list of mod panels (window key and visible label) shown by the menu. |
| `void setProyectoActual(const std::string & proyecto)` | Sets the active project and propagates it to the export dialog if it exists. |
| `void setEspacioActivo(EspacioTrabajoEditor espacio)` | Sets the workspace that appears selected. |
| `void setOnCambiarEspacio(std::function<void (EspacioTrabajoEditor)> cb)` | Sets the callback invoked when another workspace is chosen. |
| `void dibujarPanelSimulacion()` | Draws a narrow strip at the top of the viewport, above the rest of the interface, with only the simulation buttons and status. |
| `const std::string & proyectoActual() const` | Returns the name of the active project. |
| `void abrirDialogoExportacion()` | Creates the export dialog with the active project if it does not exist and flags it to be shown. |
| `void abrirDialogoExportacionAndroid(bool desplegarEnDispositivo)` | Creates a new export dialog with Android selected (and, if requested, deployment on completion) and flags it to be shown. |
| `ExportDialog * dialogoExportacion() const` | Returns the open export dialog, or `nullptr` if there is none. |
| `void initGUI() override` | Pushes this instance's ImGui identifier. |
| `void contentGUI() override` | Draws the menu bar, the toolbar and the status bar. |
| `void endGUI() override` | Pops the ImGui identifier pushed in `initGUI`. |
| `void printGUI() override` | If the interface is visible, runs `initGUI`, `contentGUI` and `endGUI`. |

#### `enum SceneMenuBarInterface::AccionSimulacion`

Simulation action requested by the buttons: `IniciarDepuracion`, `IniciarJuego`, `Pausa`, `Reset` or `Terminar`.

#### `struct SceneMenuBarInterface::AccionesEditor`

Callbacks of the Edit and Object menus: undo, redo, select all objects, delete the selection, create an object or camera, their enablement conditions, and the shortcut map provider for displaying the keys.

### [`GUI/SceneGUI/SceneMenuBarInterface.cpp`](../../FunshiEngineGL/src/GUI/SceneGUI/SceneMenuBarInterface.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `static const char * etiquetaVentana(const std::string & nombre)` | Returns the localized display name of the windows toggled from the Windows menu, or `nullptr` for the others. |

### [`GUI/SceneGUI/SceneObjectTree.h`](../../FunshiEngineGL/src/GUI/SceneGUI/SceneObjectTree.h)

#### `class SceneObjectTree`

Reusable widget that draws the scene hierarchy inside the active window: one row per `GameObject` with icon, name and id, persistent open state by id, search filter, single, multiple and range selection, inline renaming, context menus, modal dialogs, copy, cut and paste, and drag and drop. Tree modifications are applied through undoable commands after the traversal; it subscribes to the `EventBus` to discard pointers to deleted objects. The range-selection anchor, the clipboard and the objects of the Delete dialog are stored as `ObjetoHandle` and resolved in the registry when used.

| Function | Description |
|---|---|
| `SceneObjectTree() = default` | Default constructor: no linked scene. |
| `~SceneObjectTree()` | Cancels the event bus subscription. |
| `SceneObjectTree(const SceneObjectTree &) = delete` | Deleted copy constructor: `SceneObjectTree` cannot be copied. |
| `SceneObjectTree & operator =(const SceneObjectTree &) = delete` | Deleted copy assignment operator: `SceneObjectTree` cannot be copied. |
| `void bindScene(SceneRegistry * value,EditorController * controller,EventBus * bus,bool preservarEstado=false)` | Binds the tree to the scene, the editor and the bus, resets its state (keeping the open nodes if `preservarEstado`), and subscribes to clear references when objects are deleted or the scene is emptied. |
| `void setIconosGUI(IconosGUI * iconos)` | Sets the interface's icon provider. |
| `void setNombreEscena(std::function<std::string ()> nombre)` | Sets the function that provides the open scene's name for the root row. |
| `void setResolutorIconos(const CatalogoIconos * resolutor)` | Sets the catalog that resolves each row's icon according to the object's main component. |
| `void setProveedorAtajos(std::function<const MapaAtajosEditor * ()> proveedor)` | Sets the function that returns the current shortcut map, used for the multi-selection modifiers. |
| `void setFiltro(const char * filtro)` | Sets the search text; `nullptr` or empty shows all objects. |
| `void draw()` | Draws the scene row and the filtered tree, resolves on mouse release the single, toggled or range selection, applies the deferred operations, handles the shortcuts, deselects with a click on empty space and draws the modal dialogs. The visible rows are flattened before drawing with `aplanarFilasJerarquia` and only those within the window are drawn. |
| `bool sinResultados() const` | Returns `true` if the last filtered `draw` found no object. |
| `const std::set<int> & nodosAbiertos() const` | Returns the ids of the objects whose node is open. |
| `const std::vector<GameObject * > & ordenVisible() const` | Returns in preorder the objects of the visible rows of the last frame (open nodes and filter), without the row being renamed, even if they are outside the window and were not drawn. |
| `std::size_t filasDibujadas() const` | Returns how many object rows the last `draw()` drew: those within the window, the one being renamed, the one with its context menu open and the one being dragged. |
| `void fijarNodosAbiertos(const std::set<int> & ids)` | Replaces the ids of open nodes and marks that ImGui must synchronize their open state on the next draw. |
| `TreeIG::RowResult drawRow(GameObject * object,bool wasOpen)` | Draws an object's row (inline rename field if it is being edited, or background, arrow, icon, name and id), records the click for selection, opens renaming on double click, offers the context menu and handles dragging of objects, files and components, leaving the operations deferred. Returns the row's result for the traversal. |
| `void dibujarFilas()` | Draws the flattened rows with `ImGuiListClipper`. The row being renamed (taller) is drawn separately between the upper and lower spans; the one whose context menu was open in the previous frame and the one being dragged are included even if they are outside the window. |
| `void dibujarFila(std::size_t indice)` | Draws row `indice` with the same ID stack and the same indentation it would have inside the open `TreeNode`s of its ancestors (for each ancestor, its id, the `##fila` id and one indentation level) and updates the open nodes if the user clicked the arrow. |
| `void dibujarFilaEscena()` | Draws the root row with the scene name: selects it on click, offers a menu to create objects, view properties or clear the scene, and accepts dropped objects to move them to the top level. |
| `std::string nombreEscenaVisible() const` | Returns the scene's name given by the configured function or, if it is empty, the name of the root object. |
| `void applyDeferredOperations()` | Applies after the traversal, with undoable and grouped commands, the pending operations: reparent, apply a dropped file, clone a dragged component, create objects or interface elements, unnest to the root, empty the scene, delete and paste (duplicate and, if cut, delete the originals). |
| `void resetState(bool limpiarNodosAbiertos=true)` | Discards pending pointers and operations, the current selection and the clipboard; if `limpiarNodosAbiertos`, it also forgets the open nodes. |
| `void unbind()` | Cancels the event bus subscription, if any. |
| `void dibujarDialogosModales()` | Draws the active dialog: change id (positive, or 0 for the root; with an id already used by another object the dialog stays open and shows the warning), rename, delete one or several objects, clear the scene or create a prefab, and on confirmation applies the change or leaves the operation deferred. |
| `void manejarAtajos()` | With the window focused and no active field, saves the selection without descendants to the clipboard with Ctrl+C or Ctrl+X and, with Ctrl+V, schedules pasting it under the selected object or at the root. |
| `static bool esDescendiente(GameObject * nodo,GameObject * ancestro)` | Returns `true` if `ancestro` appears among the parents of `nodo`. |
| `static std::vector<ObjetoHandle> handlesDe(const std::vector<GameObject * > & objetos)` | Returns the handles of the non-null objects, in the same order. |
| `std::vector<GameObject * > resolverObjetos(const std::vector<ObjetoHandle> & handles) const` | Returns the scene objects with those handles, in the same order, skipping those no longer registered; with no bound scene it returns an empty list. |
| `void prepararFiltro()` | Traverses the tree once per frame to note the objects with children and, if there is a filter, the visible ones (those that match and their ancestors); marks whether there were no matches. |
| `ImTextureID iconoDe(GameObject * object) const` | Returns the object's icon according to its most representative component, or the generic object icon if the catalog gives none. |

#### `enum SceneObjectTree::DialogoTipo`

Active modal dialog of the tree: `Ninguno`, `CambiarID`, `Renombrar`, `Eliminar`, `CrearPrefab` or `VaciarEscena`.

### [`GUI/SceneGUI/SceneSelectedInterface.h`](../../FunshiEngineGL/src/GUI/SceneGUI/SceneSelectedInterface.h)

#### `class SceneSelectedInterface`

Scene hierarchy window (`SelectedObjects`), derived from `GeneralUserInterface`. Draws a bar with a create button and a search box and delegates the tree to `SceneObjectTree`; the selection is read from and written to the `EditorController`.

| Function | Description |
|---|---|
| `void dibujarMenuCrear()` | Draws, if open, the create button popup with the simple object and camera options. |
| `SceneSelectedInterface(bool stateGUI)` | Creates the `SelectedObjects` window with the given visibility. |
| `void bindScene(SceneRegistry * value,EditorController * controller,EventBus * bus,bool preservarEstado=false)` | Binds the window and its tree to the scene, the editor and the bus; if the state is not preserved, clears the editor's selection. |
| `SceneObjectTree & arbolObjetos()` | Returns the window's tree widget. |
| `void setNombreEscena(std::function<std::string ()> nombre)` | Passes to the tree the function that provides the scene name. |
| `void setIconosGUI(IconosGUI * iconosG)` | Sets the icon provider on the window and on its tree. |
| `void setResolutorIconos(const CatalogoIconos * resolutor)` | Passes to the tree the per-component icon catalog. |
| `void setAccionesCrear(std::function<void ()> objeto,std::function<void ()> camara)` | Sets the create button callbacks for a simple object and a camera. |
| `void setProveedorAtajos(std::function<const MapaAtajosEditor * ()> proveedor)` | Passes to the tree the function that returns the current shortcut map. |
| `virtual ArbolEnlazado<GameObject * > * getEntitysTree()` | Returns the scene's object tree, or `nullptr` if there is no scene. |
| `virtual GameObject * getReturnableEntity()` | Returns the object selected in the editor, or `nullptr`. |
| `virtual void setReturnableEntity(GameObject * object)` | Selects the object in the editor. |
| `virtual ListaDE<GameObject * > * getGameObjects()` | Returns the scene's object list, or `nullptr` if there is no scene. |
| `void initGUI() override` | Applies the editor style, opens the window and pushes the instance's ImGui identifier. |
| `void contentGUI() override` | Draws the bar with the create button and the search box and, in a child window, the box with the filtered tree and a context menu to create a simple object (through an undoable command) or an interface element at the root. |
| `void endGUI() override` | Pops the ImGui identifier, closes the window and restores the style. |
| `void printGUI() override` | If the window is visible, runs `initGUI`, `contentGUI` and `endGUI`. |
| `void createGameObject(GameObject * newGameObject)` | Takes ownership of the raw object and creates it at the root through the `std::unique_ptr` overload. |
| `void createGameObject(std::unique_ptr<GameObject> object)` | Creates the object as a child of the scene root through the editor; does nothing without an object or without an editor. |
| `void addChildGameObject(GameObject * parent,GameObject * object)` | Takes ownership of the object and creates it as a child of `parent` through the editor; without a parent or without an editor the object is destroyed. |
| `void replaceRootGameObject(GameObject * newRoot)` | Takes ownership of the object, empties the scene from the editor and installs it as the new root. |
| `void clearGameObjects()` | Clears the scene through the editor or, without an editor, directly in the registry. |
| `void refreshGameObjectView()` | Asks the scene to regenerate its object view. |
| `bool deleteObjectByID(int id)` | Deletes the object with that id through the editor. Returns `true` if it was deleted. |

### [`GUI/SceneGUI/SeleccionArbol.h`](../../FunshiEngineGL/src/GUI/SceneGUI/SeleccionArbol.h)

#### Free and internal functions

| Function | Description |
|---|---|
| `template<typename T> T anteriorVisible(const std::vector<T> & ordenVisible,const T & actual,const T & vacio)` | Returns the element before `actual` in the visible order: `vacio` if the list is empty, the last one if `actual` is not present, and the first one if it is already the first. |
| `template<typename T> std::vector<T> todosSinRaiz(const std::vector<T> & ordenVisible,const T & raiz,const T & vacio)` | Returns the elements of the visible order excluding the root and the `vacio` values. |

## GUI/SimuladorMovil

Simulation of mobile device screens in the editor's scene view. Defines phone and tablet profiles with their resolution and safe area, computes the effective screen according to the orientation and draws the device chassis with the scene texture, the safe area and a touch indicator.

### [`GUI/SimuladorMovil/PerfilDispositivoMovil.h`](../../FunshiEngineGL/src/GUI/SimuladorMovil/PerfilDispositivoMovil.h)

#### `enum OrientacionMovil`

Orientation of the simulated phone screen: `Horizontal` or `Vertical`.

#### `struct SafeAreaMovil`

Safe area margins of a mobile screen, in pixels: top, bottom, left and right.

#### `struct PerfilDispositivoMovil`

Profile of a simulated mobile device: identifier, display name, resolution in landscape orientation, whether it has a notch, and safe area margins in landscape.

#### `struct ResolucionMovil`

Resolution in pixels of the simulated screen (width and height) for the chosen orientation.

#### `struct RectPantallaSimulada`

On-screen rectangle where the simulated screen is drawn: position, size and scale applied relative to the device resolution.

| Function | Description |
|---|---|
| `bool valida() const` | Returns `true` if the rectangle has width and height greater than 1 and a positive scale. |

#### Free and internal functions

| Function | Description |
|---|---|
| `inline const std::array<PerfilDispositivoMovil,5> & perfilesPredefinidos()` | Returns the static table of five predefined device profiles: 16:9 HD phone, Google Pixel 8, Samsung Galaxy S24, 18:9 phone and 16:10 tablet. |
| `inline ResolucionMovil calcularResolucionEfectiva(const PerfilDispositivoMovil & perfil,OrientacionMovil orientacion)` | Returns the profile's effective resolution (with a minimum of 160 pixels per side), swapping width and height in portrait orientation. |
| `inline SafeAreaMovil calcularSafeAreaEfectiva(const PerfilDispositivoMovil & perfil,OrientacionMovil orientacion)` | Returns the effective safe area: the profile's in landscape; in portrait, the notch margin moves to the top edge, the bottom one is kept and the sides are set to 0. |
| `inline RectPantallaSimulada ajustarEnContenedor(float panelX,float panelY,float panelW,float panelH,int resW,int resH,float margenBisel=24.0f)` | Computes the centered rectangle in which the `resW` × `resH` screen fits inside the panel, subtracting `margenBisel` at each edge and preserving the aspect ratio (minimum scale 0.05). Returns an empty rectangle if the resolution is not positive. |
| `inline bool mapearPuntoPantalla(float mouseX,float mouseY,const RectPantallaSimulada & rect,int resW,int resH,float & outX,float & outY)` | Converts the mouse position into coordinates of the simulated screen (in device pixels) and writes them into `outX` and `outY`. Returns `false` if the rectangle is not valid or the point falls outside it. |

### [`GUI/SimuladorMovil/SimuladorTelefonoGUI.h`](../../FunshiEngineGL/src/GUI/SimuladorMovil/SimuladorTelefonoGUI.h)

#### `class SimuladorTelefonoGUI`

Phone simulator of the editor's scene view. Stores whether it is active, the device profile (predefined or custom), the orientation and the safe area and touch indicator options; draws the controls bar, the device frame with the scene texture and the touch indicator, and exposes the screen rectangle for mapping input.

| Function | Description |
|---|---|
| `bool activo() const` | Returns `true` if the phone view is active. |
| `void establecerActivo(bool a)` | Enables or disables the phone view. |
| `void alternar()` | Toggles the phone view between active and inactive. |
| `OrientacionMovil orientacion() const` | Returns the current orientation of the simulated screen. |
| `void alternarOrientacion()` | Toggles the orientation between landscape and portrait. |
| `PerfilDispositivoMovil perfilActual() const` | Returns the selected profile; if it is the custom one, builds one with the chosen resolution clamped to 240–3840 × 240–2160, without a notch and with a bottom margin of 16. |
| `ResolucionMovil resolucionActual() const` | Returns the effective resolution of the current profile in the current orientation. |
| `SafeAreaMovil safeAreaActual() const` | Returns the effective safe area of the current profile in the current orientation. |
| `bool mostrarSafeArea() const` | Returns `true` if the safe area outline is drawn. |
| `bool simularTactil() const` | Returns `true` if the touch indicator is drawn over the simulated screen. |
| `const RectPantallaSimulada & rectPantalla() const` | Returns the rectangle of the simulated screen computed in the last draw. |
| `void limpiarRectPantalla()` | Resets the simulated screen rectangle to empty. |
| `float renderBarraControles(ImTextureID iconoEscritorio=ImTextureID_Invalid,ImTextureID iconoTelefono=ImTextureID_Invalid,OpcionesVistaEscena * opcionesVista=nullptr,bool mallaDisponible=true)` | Draws the scene view overlay bar: Desktop/Phone selector, Shaded/Wireframe mode (if `mallaDisponible`), grid, gizmo and statistics toggles and, with the phone active, device selector and custom resolution, orientation, safe area, touch and a menu to launch the Android emulator or scrcpy. Returns the height consumed. |
| `RectPantallaSimulada dibujarMarcoYTextura(ImDrawList * drawList,ImTextureID texturaEscena,float areaX,float areaY,float areaW,float areaH)` | Draws with `drawList` the background, the phone chassis with shadow and side buttons, the scene texture with the V coordinate flipped, the notch, the gesture bar and optionally the safe area. Stores and returns the simulated screen's rectangle, empty if the area is too small. |
| `void dibujarIndicadorTactil(ImDrawList * drawList) const` | Draws a circle under the cursor if it is over the simulated screen, larger and highlighted while the left button is held down; does nothing if the simulator or the touch option is disabled. |

## GUI/Tema

The editor's ImGui-based visual theme: interface scale according to the monitor or the user's preference, loading of the Noto Sans fonts (regular, bold and monospaced, with Japanese merged in) and application of the light or dark style with an accent color. It also resolves the semantic error, warning, success and dimmed text colors used by the panels.

### [`GUI/Tema/Escala.h`](../../FunshiEngineGL/src/GUI/Tema/Escala.h)

#### Free and internal functions

| Function | Description |
|---|---|
| `inline float px(float pixelesDeDiseno)` | Converts a measurement in design pixels (intended for a 13 px font) into real pixels, scaling it by ImGui's current font size. |
| `inline ImVec2 px(float x,float y)` | Converts a pair of measurements in design pixels into an `ImVec2` in real pixels using `px(float)` on each component. |

### [`GUI/Tema/EscalaInterfaz.h`](../../FunshiEngineGL/src/GUI/Tema/EscalaInterfaz.h)

#### Free and internal functions

| Function | Description |
|---|---|
| `void fijarPreferencia(float factor)` | Stores the scale preference chosen in Options: 0 means automatic (the monitor's) and any other value is the chosen factor; negative values are stored as 0. |
| `float preferencia()` | Returns the stored scale preference (0 indicates automatic). |
| `void fijarEscalaDelMonitor(float escala)` | Stores the scale the system reports for the window's monitor; ignores non-positive values. |
| `float vigente()` | Returns the scale in use: the user's preference if positive or, otherwise, the monitor's, clamped to [0.5, 4]. |
| `bool tomarCambio()` | Returns `true` if the current scale changed since the last query and records it as reported; used to reapply the style only once outside an ImGui frame. |

### [`GUI/Tema/FuentesEditor.h`](../../FunshiEngineGL/src/GUI/Tema/FuentesEditor.h)

#### Free and internal functions

| Function | Description |
|---|---|
| `bool cargar()` | Loads into the ImGui atlas Noto Sans regular, bold and monospace, merging the Japanese font into each one, and sets the style's base size. If the regular one is missing it uses ImGui's default font and returns `false`; missing optional fonts are reported on `stderr`. |
| `ImFont * negrita()` | Returns the bold Noto Sans font or, if it was not loaded, the current ImGui font; never returns `nullptr` after `cargar`. |
| `ImFont * monoespaciada()` | Returns the Noto Sans Mono font used by the terminal and the code editor or, if it was not loaded, the current ImGui font; never returns `nullptr` after `cargar`. |

### [`GUI/Tema/FuentesEditor.cpp`](../../FunshiEngineGL/src/GUI/Tema/FuentesEditor.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `void cargarBufferJapones(const std::string & ruta)` | Reads into the internal buffer the entire contents of the Japanese font file at `ruta`; if the path is empty or reading fails, the buffer is left empty. |
| `void fusionarJapones()` | Merges the Japanese font stored in memory with the last font added to the ImGui atlas, without the atlas taking ownership of the buffer; does nothing if the buffer is empty. |

### [`GUI/Tema/TemaEditor.h`](../../FunshiEngineGL/src/GUI/Tema/TemaEditor.h)

#### `enum TemaEditor::RolColor`

Semantic colors that panels request instead of hard-coding an `ImVec4`: `Error`, `Aviso`, `Exito` and `Atenuado`. They are resolved according to the light or dark theme and the black-and-white mode.

#### Free and internal functions

| Function | Description |
|---|---|
| `ImVec4 acento(const Apariencia & ap)` | Returns the profile's accent color, always opaque; in black-and-white mode it returns it converted to gray. |
| `void aplicarEstilo(const Apariencia & ap)` | Applies to ImGui the profile's full style starting from the factory style: light or dark theme, custom base roles, rounding and spacing, roles derived from the accent color (fields, headers, borders, links and dock tabs), desaturation in black-and-white mode, and the current size and font scale. Stores the profile as current; applying it twice with the same profile gives the same result. |
| `void reaplicarEstilo()` | Reapplies the last appearance profile with `aplicarEstilo`, for example when changing the interface scale. |
| `ImVec4 color(RolColor rol,const Apariencia & ap)` | Returns the role's color for the given profile: the profile's custom color if it exists or, otherwise, a predefined tone that is dark for a light theme or light for a dark theme; in black-and-white mode it converts it to gray. Does not require an ImGui context. |
| `ImVec4 color(RolColor rol)` | Returns the role's color for the last profile applied with `aplicarEstilo`. |
| `void texto(RolColor rol,const char * formato,...)` | Draws `printf`-style formatted text using the given role's color, equivalent to `ImGui::TextColored`. |

### [`GUI/Tema/TemaEditor.cpp`](../../FunshiEngineGL/src/GUI/Tema/TemaEditor.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `ImVec4 conAlpha(const ImVec4 & c,float a)` | Returns a copy of the color with the alpha channel replaced by `a`. |
| `ImVec4 escalar(const ImVec4 & c,float f)` | Returns the color with its RGB components multiplied by `f`, keeping the alpha. |
| `ImVec4 aGris(const ImVec4 & c)` | Returns the color converted to gray according to its luminance, keeping the alpha. |
| `ImVec4 mezclar(const ImVec4 & base,const ImVec4 & con,float t)` | Linearly blends the RGB of `base` toward that of `con` according to `t` (0 returns `base` and 1 returns `con`) and keeps the alpha of `base`. |
| `ImVec4 aImVec4(const ColorOpcional & c)` | Converts a `ColorOpcional` into an `ImVec4` by copying its four RGBA components. |
| `void pisar(ImGuiStyle & s,const Apariencia & ap,RolTema rol,ImGuiCol col)` | Replaces the ImGui style color `col` with the color of the role `rol` from the appearance profile, only if the user customized it. |
| `Apariencia & perfilVigente()` | Returns a reference to the last applied appearance profile, stored in a static variable that the panels query when requesting colors by role. |

## GUI/Terminal

The editor's Console window. Brings together in two tabs the editor log (provided by another interface) and an integrated terminal that runs a shell in the project directory through `TerminalSession` and `TerminalEmulator`, draws it cell by cell with ImGui (including vector box-drawing, block and Braille glyphs) and translates keyboard, mouse and clipboard into xterm sequences.

### [`GUI/Terminal/TerminalGlifos.h`](../../FunshiEngineGL/src/GUI/Terminal/TerminalGlifos.h)

#### Free and internal functions

| Function | Description |
|---|---|
| `inline ImU32 colorConEscalaAlfa(ImU32 col,float factor)` | Returns the color with its alpha channel multiplied by `factor` and clamped to [0, 255]. |
| `inline bool dibujarVectorial(ImDrawList * dl,char32_t cp,ImVec2 pos,float w,float h,ImU32 col)` | Draws in the cell (`pos`, `w`, `h`) the Braille glyphs (U+2800–U+28FF), block elements (U+2580–U+259F) and box-drawing characters (U+2500–U+257F) with pixel-aligned vector primitives. Returns `false` if the code point does not belong to those ranges or is not supported, so that it is drawn as text. |

### [`GUI/Terminal/TerminalInterface.h`](../../FunshiEngineGL/src/GUI/Terminal/TerminalInterface.h)

#### `class TerminalInterface`

Console window of the editor, derived from `GeneralUserInterface`. Shows a Log tab with content and a bar provided by callbacks, and a Terminal tab that launches a shell in the project directory, emulates its screen with `TerminalEmulator` and handles selection, history, clipboard, keyboard and mouse.

| Function | Description |
|---|---|
| `explicit TerminalInterface(bool visible)` | Creates the window with the given visibility, builds the list of available shells (PowerShell and cmd on Windows; `$SHELL` and known executable shells on other systems) and sizes the emulator to 80×24. |
| `void setDirectorioProyecto(const std::string & directorio)` | If the directory changes, stores it, stops the active session and resets the focus, the selection and the history scroll. |
| `void setContenidoRegistro(std::function<void ()> dibujar)` | Sets the function that draws the contents of the Log tab. |
| `void setBarraRegistro(std::function<void ()> dibujar)` | Sets the function that draws the log controls in the Console bar. |
| `void mostrarRegistro()` | Makes the Log tab selected in the next frame. |
| `void contentGUI() override` | Draws the Terminal tab: bar with project, shell selector and start, interrupt or close; fits columns and rows to the space, processes the shell's output, returns its responses and paints backgrounds, selection, text, glyphs and cursor. Then handles mouse, context menu and keyboard. |
| `void printGUI() override` | Opens the window if it is visible, draws the Log and Terminal tab selector with the log bar and shows the content of the chosen tab; without log content it always shows the terminal. |
| `void iniciar()` | Starts the chosen shell in the project directory with the current dimensions, resets the emulator, the history and the selection and gives focus to the terminal. If there is no project or the session does not start, stores the error. |
| `void limpiarSeleccion()` | Discards the text selection and its drag state. |
| `void enviarPegadoPortapapeles()` | Sends the clipboard text to the shell with line breaks converted to carriage returns and, if the emulator requests it, wrapped in bracketed paste markers. |
| `void copiarSeleccionAlPortapapeles() const` | Copies the text of the selected cells to the clipboard, line by line and without trailing spaces. |
| `void procesarTecladoTerminal()` | With the terminal focused and no popups open, captures the keyboard and sends to the shell the sequences for Enter, Tab, Backspace, Escape, xterm special keys, Ctrl combinations and UTF-8 text (with an ESC prefix for Alt), and handles copy and paste. |
| `void procesarRatonTerminal(const ImVec2 & origen,float anchoCaracter,float altoLinea,bool hovered)` | Converts the mouse position into a cell and, if the terminal application captures the mouse, sends it clicks, drags, motion and wheel; otherwise, scrolls the history with the wheel and manages the selection. A click outside removes the focus. |
| `void enviarEventoRaton(int boton,int col1,int fila1,bool presionado,bool movimiento)` | Sends the shell a mouse event with button, column and row (1-based) and modifiers, in SGR format if the emulator requested it or in X10 format if the coordinates do not exceed 223. |
| `const TerminalEmulator::Celda * celdaVisibleEn(unsigned x,unsigned y) const` | Returns the visible cell at (`x`, `y`) taking the scrollback offset into account, or `nullptr` if it is out of range. |
| `~TerminalInterface()` | Stops the shell session. |

### [`GUI/Terminal/TerminalInterface.cpp`](../../FunshiEngineGL/src/GUI/Terminal/TerminalInterface.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `std::string caracterUtf8(unsigned int caracter)` | Encodes a Unicode code point in UTF-8; returns an empty string for surrogates or out-of-range values. |
| `void resolverColoresCelda(const TerminalEmulator::Celda & c,ImU32 & fg,ImU32 & bg,bool & pintarBg)` | Computes a cell's foreground and background colors from its RGB color or the 256-color palette (with bold brightening), applies reverse video and dimming, and indicates in `pintarBg` whether the background must be drawn. |
| `int codigoModificadorXterm(const ImGuiIO & io)` | Returns the xterm modifier code (1 + Shift·1 + Alt·2 + Ctrl·4) according to the pressed keys. |
| `std::string secuenciaEspecialXterm(ImGuiKey tecla,int mod,bool cursorApp)` | Returns the xterm escape sequence for arrows, Home, End, Insert, Delete, Page Up, Page Down and F1–F12 with the given modifier, using application cursor mode if `cursorApp`; empty string for other keys. |
| `bool esAsciiSimpleBatch(const std::string & texto)` | Returns `true` if the text is a single printable ASCII character, suitable for grouping into a text run. |

## GUI/Widgets

Library of ImGui controls shared by the editor panels. Defines the gray palette derived from the theme, the compact Inspector style, label-value rows (numbers, vectors with colored axes, sliders, colors, combos, text), collapsible component boxes, standard modals and panel controls such as tabs, search boxes, segmented groups, list rows, breadcrumbs, cards, menus and level filters; it also includes the search box matching rules.

### [`GUI/Widgets/Busqueda.h`](../../FunshiEngineGL/src/GUI/Widgets/Busqueda.h)

#### Free and internal functions

| Function | Description |
|---|---|
| `inline char minuscula(char c)` | Returns the uppercase ASCII letter `c` converted to lowercase; any other byte, including UTF-8 ones, is returned unchanged. |
| `inline bool filtroVacio(const char * filtro)` | Indicates whether the filter is null, empty or made up only of spaces and tabs, in which case it filters nothing. |
| `inline bool coincide(const char * texto,const char * filtro)` | Indicates whether `texto` contains `filtro`, ignoring ASCII case and the leading and trailing spaces and tabs of the filter. Returns `true` if the filter is empty and `false` if `texto` is null. |
| `inline bool coincide(const std::string & texto,const char * filtro)` | Overload of `coincide` for a `std::string`: applies the same search on `texto.c_str()`. |

### [`GUI/Widgets/Widgets.h`](../../FunshiEngineGL/src/GUI/Widgets/Widgets.h)

#### `struct Widgets::Edicion`

State of an edit returned by the controls: `cambio` (changed this frame), `empezo` (the field was activated) and `termino` (released after changing). Allows panels to group a drag into a single undo command.

| Function | Description |
|---|---|
| `Edicion & operator \|=(const Edicion & otra)` | Combines another edit with this one by logical OR field by field and returns `*this`. |
| `explicit operator bool() const` | Explicit conversion to `bool`: returns `cambio`. |

#### `struct Widgets::Paleta`

Neutral editor grays for the window, boxes, headers, borders, fields (normal, hovered, active, border) and buttons. They are derived from the current theme: dark grays with the dark theme and light ones with the light theme.

#### `struct Widgets::CampoObjeto`

Data of a reference field to an asset or object: displayed name, text for the empty state, detail for the tooltip, and icon.

#### `struct Widgets::AccionCampoObjeto`

Actions detected on a reference field: `elegir` (the selection button was pressed) and `doble` (double-click on the field).

#### `struct Widgets::OpcionesCaja`

Options of a component box: icon, pointer to the active checkbox (`nullptr` for no checkbox), whether it starts open, whether it is forced open this frame, whether the background stretches to the end of the window, and whether the three-dot menu is omitted.

#### `struct Widgets::ResultadoCaja`

Result of `comenzarCaja`: whether the box remained open, whether the three-dot menu was pressed, and whether the active checkbox changed.

#### `struct Widgets::Segmento`

Segment of a group of attached buttons: optional icon, text and tooltip.

#### `enum Widgets::Nivel`

Level of a message for the console symbols and filters: `Info`, `Aviso` or `Error`.

#### Free and internal functions

| Function | Description |
|---|---|
| `std::uint64_t contadorEdiciones()` | Returns the global counter of edits produced by the `Widgets` controls; the Inspector compares it before and after drawing a panel to mark the object as modified. |
| `void notificarEdicion()` | Increments the global edit counter by one. |
| `void fijarFuenteTitulo(ImFont * fuente)` | Registers the bold font used by box and card titles. |
| `ImFont * fuenteNegrita()` | Returns the registered title font or, if there is none, the current ImGui font. |
| `Paleta paleta()` | Returns the `Paleta` corresponding to the current theme, with distinct fixed values for the dark and light themes. |
| `void comenzarEstilo()` | Pushes the palette colors (window background, fields, borders, buttons, separators, slider) and the compact Inspector metrics, and increments the nesting counter. Must be called before `ImGui::Begin` and closed with `terminarEstilo`. |
| `void terminarEstilo()` | Pops the colors and sizes pushed by `comenzarEstilo` and decrements the nesting; if no style is open, it does nothing. |
| `ImVec4 colorBarraFija()` | Returns the background color of the fixed strips (menu bar and status bar): dark gray with the dark theme and light gray with the light theme. |
| `float anchoModalEstandar()` | Returns the standard width of modals (460 scaled pixels). |
| `bool comenzarModal(const char * titulo,bool * abierto=nullptr,ImGuiWindowFlags flags=ImGuiWindowFlags_AlwaysAutoResize\|ImGuiWindowFlags_NoSavedSettings,const ImVec2 & tamanoInicial=ImVec2 (0.0f,0.0f))` | Opens a modal popup centered in the viewport with the editor style. With `AlwaysAutoResize` it fixes the width (`tamanoInicial.x` or the standard, up to 90 % of the viewport) and only lets the height adjust; returns `true` if the modal is open, and if it returns `false` it has already restored the style. |
| `void terminarModal()` | Closes the modal popup and pops the background color and style applied by `comenzarModal`. |
| `float ladoIconoCabecera()` | Returns the side of the boxes' header icons: 1.4 times the font size, rounded. |
| `ImU32 colorEje(int eje)` | Returns the color of axis `eje` (0 = X red, 1 = Y green, 2 = Z blue, clamped to that range); in the black-and-white theme it returns three distinguishable grays. |
| `float bordeDerecho()` | Returns the screen X coordinate of the right edge of the available content (the open box or the window). |
| `float anchoEtiqueta()` | Returns the width of the label column of the current row: 38% of the row with a minimum of 70 scaled pixels, not exceeding half of the row. |
| `void etiqueta(const char * texto)` | Draws a row's label truncated with an ellipsis, shows the full text in a tooltip if it does not fit and leaves the cursor on the same line at the start of the value column, aligned to a whole pixel. |
| `float anchoValor()` | Returns the width from the cursor to the right edge, with a minimum of 1. |
| `Edicion campoFloat(const char * texto,float * valor,float paso=0.05f,float minimo=0.0f,float maximo=0.0f,const char * formato="%.2f")` | Draws a row with a label and a `DragFloat` that occupies the value column, with the given step, bounds and format, and returns its `Edicion`. |
| `Edicion campoVector(const char * texto,float * valores,int componentes,float paso=0.05f,float minimo=0.0f,float maximo=0.0f,const char * formato="%.2f")` | Draws a row with 1 to 4 float components on a single line; each one has a colored tab with the axis letter that can also be dragged to change the value. With a null `texto` it draws only the values from the cursor; returns the combined `Edicion`. |
| `inline Edicion campoVector3(const char * texto,float valores[3],float paso=0.05f,float minimo=0.0f,float maximo=0.0f,const char * formato="%.2f")` | Shortcut for `campoVector` with three components (X, Y, Z). |
| `inline Edicion campoVector2(const char * texto,float valores[2],float paso=0.05f,float minimo=0.0f,float maximo=0.0f,const char * formato="%.2f")` | Shortcut for `campoVector` with two components (X, Y). |
| `bool casilla(const char * texto,bool * valor)` | Draws a row with a label and a checkbox; returns `true` if it changed and increments the edit counter. |
| `bool ejesBool(const char * texto,bool * x,bool * y,bool * z)` | Draws a row with three X, Y and Z checkboxes; returns `true` if any changed and increments the edit counter. |
| `Edicion campoEntero(const char * texto,int * valor,float paso=0.1f,int minimo=0,int maximo=0)` | Draws a row with a label and a `DragInt` with the given step and bounds, and returns its `Edicion`. |
| `Edicion campoDeslizador(const char * texto,float * valor,float minimo,float maximo,const char * formato="%.2f",int banderas=0)` | Draws a row with a slider without text that occupies most of the value area and a draggable numeric field on the right, always clamped to `[minimo, maximo]`; returns the combined `Edicion` of both. |
| `Edicion campoDeslizadorEntero(const char * texto,int * valor,int minimo,int maximo,const char * formato="%d")` | Integer version of `campoDeslizador`: a `SliderInt` and a clamped `DragInt` on the right; returns the combined `Edicion` and notifies the edits. |
| `Edicion campoRango(const char * texto,float * minimo,float * maximo,float paso=0.05f,float limiteBajo=0.0f,float limiteAlto=0.0f,const char * formato="%.2f")` | Draws a row with two float fields, minimum and maximum, separated by a dash; if the maximum ends up below the minimum it sets it equal. Returns the combined `Edicion`. |
| `bool campoCombo(const char * texto,int * actual,const char * const * opciones,int cantidad)` | Draws a row with a label and a drop-down of `cantidad` options; returns `true` if the selection changed and increments the edit counter. |
| `bool campoTexto(const char * texto,char * buffer,size_t tamano,int banderas=0)` | Draws a row with a label and an `InputText` over `buffer` of `tamano` bytes with the given flags; returns the result of `InputText` and increments the edit counter if it changed. |
| `bool campoTextoMultilinea(const char * texto,std::string & valor,float alto=0.0f)` | Draws a row with a multiline text field over `valor` (default height of 3.5 lines) using a temporary buffer with 1024 extra bytes; if it changes, it updates `valor`, notifies the edit and returns `true`. |
| `void barraProgreso(float fraccion,const char * texto=nullptr,float ancho=-1.0f)` | Draws a rounded progress bar with a field background, an accent-colored fill according to `fraccion` (clamped to [0, 1]), a border and optional centered text; with `ancho` less than or equal to 0 it takes the available width. |
| `void nota(const char * formato,...)` | Draws `printf`-style formatted text in a dimmed color and with automatic line wrapping. |
| `void notaValor(const char * texto)` | Draws dimmed text that starts at the value column and wraps at the right edge of the box. |
| `void textoSeleccionable(const char * id,const std::string & texto,float ancho=-1.0f,bool fondoTransparente=true,const ImVec4 * colorTexto=nullptr)` | Draws a read-only `InputText` with a copy of `texto`, optionally without frame or background and with its own text color, and a context menu that copies the full text to the clipboard. |
| `void textoMultilineaSeleccionable(const char * id,const std::string & texto,const ImVec2 & tamano=ImVec2 (-1.0f,0.0f),bool fondoTransparente=false,const ImVec4 * colorTexto=nullptr,float maxAlto=240.0f)` | Draws a read-only multiline field with scrolling and a context menu to copy the full text. If `tamano.y` is less than or equal to 0, it estimates the height from the lines and the available width, up to `maxAlto`. |
| `Edicion campoColor(const char * texto,float * rgb,bool conHex=true)` | Draws a row with an RGB color swatch that opens a picker when pressed and, if `conHex`, a hexadecimal editor next to it; returns the combined `Edicion`. |
| `Edicion campoColor4(const char * texto,float * rgba,bool conHex=true)` | Same as `campoColor` but with an alpha channel: the swatch shows the transparency and the picker includes an alpha bar. |
| `int filaBotones(const char * const * textos,int cantidad,bool deshabilitado=false)` | Draws `cantidad` buttons that split the row's width, aligned to whole pixels; returns the index of the clicked button or -1. With `deshabilitado` it shows them as inactive. |
| `bool segmentado(const char * const * textos,int cantidad,int * elegido,int columnas=0,float ancho=0.0f)` | Draws single-choice buttons distributed in `columnas` (all in one row if 0) over `ancho` or the row width, highlighting the chosen one; returns `true` in the frame in which one is pressed and stores its index in `elegido`. |
| `AccionCampoObjeto campoObjeto(const char * texto,const CampoObjeto & campo)` | Draws a row with a sunken field that shows the reference's icon and name (or the empty text in gray) and a button with a selection symbol on the right. Leaves the field as the last item to accept drag and drop and returns the detected actions. |
| `bool seccion(const char * titulo,bool abiertaPorDefecto=false)` | Opens a collapsible subgroup (`TreeNodeEx`) without background or border that takes the available width; returns `true` if it is open, in which case it is closed with `terminarSeccion`. |
| `void terminarSeccion()` | Closes the subgroup opened by `seccion` with `TreePop`. |
| `bool botonAncho(const char * texto)` | Draws a centered button of at least 160 scaled pixels or 60% of the available width; returns `true` when it is pressed. |
| `void bloqueIcono(ImTextureID icono)` | Draws a square block two rows tall with a header background and the icon centered, and leaves the cursor to its right on the first row. |
| `ResultadoCaja comenzarCaja(const char * titulo,const char * id,const OpcionesCaja & opciones={})` | Opens a component box: draws the header with arrow, icon, optional checkbox, bold title and menu, toggles the collapsed state when clicked and, if open, applies indentation and limits the work region. Leaves the header as the last item and pushes the state (up to 8 nested boxes); it is always closed with `terminarCaja`. |
| `void terminarCaja()` | Closes the last opened box: restores the indentation and the work region, draws the body and the border with the final height on the background channel, merges the channels and leaves the cursor below the box. |
| `void comenzarEstiloPestanas()` | Pushes the tab colors and metrics of docked windows, overrides the tab colors stored in each docked window and hides the window menu button and the close cross of the selected tab until hovered. |
| `void terminarEstiloPestanas()` | Pops the tab colors and sizes and restores the saved window menu button position and minimum close-cross width. |
| `int banderasNodosDock()` | Returns the DockSpace node flags that accompany the tab style: no window menu button and no close button. |
| `void comenzarBarraPanel()` | Draws an edge-to-edge gray strip at the top of the current window with a bottom line and vertically centers the cursor in it for the bar's controls. |
| `void terminarBarraPanel()` | Places the cursor below the panel bar strip with an additional margin. |
| `bool campoBuscar(const char * id,char * buffer,size_t tamano,float ancho=0.0f,const char * pista=nullptr)` | Draws a search field with a gray hint and a magnifying glass drawn on the left; with `ancho` less than or equal to 0 it takes the rest of the row. Returns `true` if the text changed. |
| `bool botonMas(const char * id,const char * ayuda=nullptr)` | Draws a button with a "+" sign and a down arrow indicating that it opens a menu, with an optional tooltip; returns `true` when it is pressed. |
| `bool botonIcono(const char * id,ImTextureID icono,const char * ayuda=nullptr)` | Draws a square button one row tall with the icon centered and an optional tooltip; returns `true` when it is pressed. |
| `bool grupoSegmentado(const char * id,const Segmento * segmentos,int cantidad,int * elegido)` | Draws a group of single-choice segments highlighting the chosen one; returns `true` when one different from the current one is pressed and stores its index in `elegido`. |
| `float anchoGrupo(const Segmento * segmentos,int cantidad)` | Returns the total width occupied by a group of segments, including the one-pixel separation between them. |
| `int grupoInterruptores(const char * id,const Segmento * segmentos,int cantidad,const bool * activos)` | Draws a group of segments that act as independent toggles highlighted according to `activos`; returns the index of the pressed one or -1. |
| `float altoFila()` | Returns the common row height of the lists: the line height plus 6 scaled pixels, rounded. |
| `void fondoFila(const ImVec2 & minimo,const ImVec2 & maximo,bool seleccionada,bool encima)` | Draws a list row's background: soft accent with a left mark if it is selected, or highlight gray if the cursor is over it. |
| `void contenidoFila(const ImVec2 & inicio,float alto,ImTextureID icono,const char * texto,const char * extra,float derecha)` | Draws the content of a list row: small icon, text truncated with an ellipsis and, optionally, a gray value aligned to `derecha`. |
| `int migas(const char * id,const char * const * partes,int cantidad,ImTextureID icono,float ancho)` | Draws a path as breadcrumbs inside a sunken box with an icon at the beginning and arrows between parts; the last part is in normal color and the previous ones in gray and can be clicked. Returns the index of the clicked part or -1. |
| `void tarjeta(const ImVec2 & minimo,const ImVec2 & maximo,ImTextureID icono,const char * nombre,const char * tipo,bool seleccionada,bool encima,bool abierto=false,bool activo=false)` | Draws a Content panel card with an icon area, name and type in gray; highlights the border if it is selected or active and shows a top mark and a dot if the file is open in the editor. It only draws, without creating interactive items. |
| `void comenzarEstiloMenus()` | Pushes the dropdown menu style: rounded borders, margins, gray background and borders, and gray headers for the open option. |
| `void terminarEstiloMenus()` | Pops the colors and sizes pushed by `comenzarEstiloMenus`. |
| `bool opcionMenu(const char * texto,ImTextureID icono=ImTextureID_Invalid,const char * atajo=nullptr,bool marcada=false,bool habilitada=true)` | Draws a menu option with an icon or check mark, text and shortcut in a gray pill on the right, and shows it dimmed if it is disabled. Returns `true` when it is chosen while enabled. |
| `bool botonPrincipal(const char * texto,const ImVec2 & tamano)` | Draws a button with an accent-colored background and white text; with width 0 it takes the full available width. Returns `true` when it is pressed. |
| `bool filaMenu(const char * id,ImTextureID icono,const char * titulo,const char * descripcion)` | Draws a large full-width start menu row with icon, title, gray description and an arrow on the right; returns `true` when clicked. |
| `bool tarjetaOpcion(const char * id,const ImVec2 & tamano,const char * titulo,const char * texto,bool elegida,ImTextureID imagen=ImTextureID_Invalid)` | Draws a selection card with an image area in the top half, bold title and wrapped text; the chosen one has an accent border and a check mark. Returns `true` when pressed. |
| `ImU32 colorNivel(Nivel nivel)` | Returns the color of the level symbol: grayish blue for information, amber for warnings and red for errors. |
| `void simboloNivel(ImDrawList * lista,const ImVec2 & centro,Nivel nivel,float radio)` | Draws in `lista` a circle in the level's color with its letter (`i`, `!` or `x`) centered. |
| `ImU32 colorTextoNivel(Nivel nivel)` | Returns a message's text color according to its level: reddish tones for errors, amber for warnings (different in dark and light themes) and the normal color for information. |
| `int filtrosNivel(const char * id,const int * cantidades,const bool * activos)` | Draws three joined buttons (information, warnings and errors) with their symbol and the count from `cantidades`, dimming the inactive ones; returns the index of the clicked one or -1. |
| `void insigniaCantidad(ImDrawList * lista,float derecha,float centroY,int cantidad)` | Draws in `lista` a rounded badge with the number `cantidad`, right-aligned at `derecha` and vertically centered at `centroY`. |

### [`GUI/Widgets/Widgets.cpp`](../../FunshiEngineGL/src/GUI/Widgets/Widgets.cpp)

#### `struct Widgets::(anonymous)::Colores`

Colors already converted to `ImU32` used by the component boxes: body, header, hovered header, border, text and dimmed text.

#### `struct Widgets::(anonymous)::EstadoCaja`

State of an open box in the box stack: splitter of the draw list into two channels (content and background), start position, right edge, end of the header, whether it is open or stretches to the bottom, and the work region bounds that are restored when it is closed.

#### `struct Widgets::comenzarEstilo::Par`

Local pair of `comenzarEstilo` that associates an ImGui color role with the palette color pushed for it.

#### Free and internal functions

| Function | Description |
|---|---|
| `ImVec4 gris(float v)` | Returns an opaque gray `ImVec4` with all three channels equal to `v`. |
| `bool temaOscuro()` | Indicates whether the current theme is dark, that is, whether the luminance of the ImGui text color exceeds 0.5. |
| `Colores colores()` | Builds the box `Colores` from the current `Paleta` and the text colors of the ImGui style. |
| `bool temaEnGrises()` | Indicates whether the theme is black and white, by checking that the channels of the `CheckMark` color are practically equal. |
| `float redondeo()` | Returns the rounding radius of the boxes (4 scaled pixels). |
| `float margenCaja()` | Returns the inner side margin of the boxes (8 scaled pixels). |
| `float margenArribaCaja()` | Returns the margin between the header and the content of a box (5 scaled pixels). |
| `Edicion edicionDeArrastre(ImGuiID id,bool cambio)` | Builds the `Edicion` of a control that is not an ImGui field (the axis chips): marks the change in the state storage with `id`, increments the global edit counter and reports `termino` on deactivation if there were changes during the drag. |
| `Edicion edicionDelItem(bool cambio)` | Builds the `Edicion` of the last ImGui item: increments the global counter if there was a `cambio` and takes `empezo` from `IsItemActivated` and `termino` from `IsItemDeactivatedAfterEdit`. |

### [`GUI/Widgets/WidgetsModales.cpp`](../../FunshiEngineGL/src/GUI/Widgets/WidgetsModales.cpp)

#### Free and internal functions

| Function | Description |
|---|---|
| `bool esTemaOscuro()` | Indicates whether the current theme is dark according to the luminance of the ImGui text color. |
| `Edicion edicionControl(bool cambio)` | Builds the `Edicion` of the last ImGui item and calls `notificarEdicion` if there was a change. |

### [`GUI/Widgets/WidgetsPanel.cpp`](../../FunshiEngineGL/src/GUI/Widgets/WidgetsPanel.cpp)

#### `struct Widgets::(anonymous)::EstiloGuardado`

Global style values that `comenzarEstiloPestanas` modifies outside the ImGui stack (position of the window menu button and minimum width of the close cross) and that `terminarEstiloPestanas` restores.

#### Free and internal functions

| Function | Description |
|---|---|
| `ImVec4 gris(float v,float a=1.0f)` | Returns a gray `ImVec4` with all three channels equal to `v` and opacity `a`. |
| `ImVec4 acento(float alfa)` | Returns the theme's accent color (that of `CheckMark`) with opacity `alfa`. |
| `ImU32 u32(const ImVec4 & c)` | Converts an `ImVec4` to `ImU32`, applying the style's global alpha. |
| `float redondeoControl()` | Returns the rounding radius of the panels' controls (3 scaled pixels). |
| `float anchoSegmento(const Segmento & s)` | Computes the width of a segment according to its text and icon and the frame padding; a segment without text has at least the row height plus 6 scaled pixels. |
| `template<typename Activo> int dibujarSegmentos(const char * id,const Segmento * segmentos,int cantidad,Activo && activo)` | Draws a row of joined segments with invisible buttons, accent background for those marked by `activo(i)`, icon, text, tooltip and a common border; returns the index of the clicked segment or -1. |
