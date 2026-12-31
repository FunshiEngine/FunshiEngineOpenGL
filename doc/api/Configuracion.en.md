# API Reference — Configuracion

[Español](Configuracion.md) · **English** · [Português](Configuracion.pt.md) · [Русский](Configuracion.ru.md) · [Deutsch](Configuracion.de.md) · [日本語](Configuracion.ja.md)

The editor's persistent configuration and on-disk project management. Resolves the `FunshiEngine-DATA` data root and each project's paths, reads and writes in JSON the general and project configuration (appearance, keyboard shortcuts, performance, themes, external applications by extension) and maintains the project registry, the `.fnep` files, project import and the publication of the engine's location for other tools.

Each file of `FunshiEngineGL/src/` is listed with its classes, structs, unions and enums; under each type, a table lists all of its member functions. Functions that do not belong to a type (free, namespace-level or file-internal) are listed at the end of each file.

## [`Configuracion/Apariencia.h`](../../FunshiEngineGL/src/Configuracion/Apariencia.h)

### `enum RolTema`

Enumeration of the interface color roles that the user can customize: `FondoVentana`, `FondoPanel`, `FondoPopup`, `Texto`, `TextoAtenuado`, `Borde`, `BarraMenu`, `BarraTitulo` and `Campo`. `Count` indicates the number of roles and defines the size of `Apariencia::roles`.

### `enum RolEstado`

Enumeration of the interface status colors: `Error`, `Aviso`, `Exito` and `Atenuado`; `Count` gives the count and indexes `Apariencia::estados`.

### `enum SkyboxPreset`

Enumeration of the viewport's procedural skybox presets: `Personalizado` (uses the background colors defined by the user), `DiaDespejado`, `Atardecer`, `NocheEstrellada`, `Nublado` and `Estudio`. Their integer values are persisted in the configuration.

### `struct ColorOpcional`

RGBA color that may or may not be customized. When `personalizado` is false the value of `rgba` is ignored and the consumer uses the theme color; it is used by the roles, states, highlight and markers of `Apariencia`.

| Function | Description |
|---|---|
| `void fijar(float r,float g,float b,float a=1.0f)` | Marks the color as custom and assigns the components `r`, `g`, `b` and `a` (alpha 1 by default). |
| `void restablecer()` | Resets the color to the initial state: not customized and RGBA (0, 0, 0, 1). |

### `struct Apariencia`

Editor appearance profile: light or dark theme, black-and-white mode, accent color, viewport sky colors or skybox preset, floor fade radius, collider wireframe color, and customizable colors per role, state, highlight, and light and camera markers. It is saved in the general configuration and consumed by the ImGui theme and the viewport render through `AparienciaUtil`.

| Function | Description |
|---|---|
| `ColorOpcional & rol(RolTema r)` | Returns a modifiable reference to the customizable color of role `r`. |
| `const ColorOpcional & rol(RolTema r) const` | Returns a constant reference to the customizable color of role `r`. |
| `ColorOpcional & estado(RolEstado e)` | Returns a mutable reference to the color of state `e`. |
| `const ColorOpcional & estado(RolEstado e) const` | Returns a constant reference to the color of state `e`. |
| `void restablecer()` | Resets the entire profile to the default values of `Apariencia`. |

### Free and internal functions

| Function | Description |
|---|---|
| `inline bool operator ==(const ColorOpcional & a,const ColorOpcional & b)` | Compares two `ColorOpcional`: they are equal if neither is customized, or if both are and have all four components identical. |
| `inline bool operator !=(const ColorOpcional & a,const ColorOpcional & b)` | Returns the negation of `operator==` between two `ColorOpcional`. |
| `inline bool operator ==(const Apariencia & a,const Apariencia & b)` | Compares two appearance profiles field by field: accent, backgrounds, collider color, roles, states, theme flags, skybox preset, blur radius, highlighting and markers. |
| `inline bool operator !=(const Apariencia & a,const Apariencia & b)` | Returns the negation of `operator==` between two `Apariencia`. |
| `inline float luminancia(float r,float g,float b)` | Returns the linear luminance of an RGB color with the coefficients 0.2126, 0.7152 and 0.0722. |
| `inline void aGris(const float in[3],float out[3])` | Converts the color `in` to gray by writing its luminance into the three components of `out`. |
| `inline bool esSkyboxPresetValido(int valor)` | Returns `true` if `valor` is in the range of valid skybox presets. |
| `inline SkyboxPreset skyboxPresetDesdeEntero(int valor)` | Converts an integer into `SkyboxPreset`; returns `Personalizado` if the value is out of range. |
| `inline const char * claveSkyboxPreset(SkyboxPreset p)` | Returns the text key of a skybox preset (`"personalizado"`, `"dia_despejado"`, `"atardecer"`, `"noche_estrellada"`, `"nublado"` or `"estudio"`) used when serializing. |
| `inline SkyboxPreset skyboxPresetDesdeClave(const char * clave)` | Converts a text key into `SkyboxPreset`; returns `Personalizado` if the key is null or not recognized. |
| `inline SkyboxPreset skyboxPresetEfectivo(const Apariencia & ap)` | Returns the skybox preset actually applied: `Personalizado` if black-and-white mode is enabled, or the validated saved preset otherwise. |
| `inline void fondoEfectivoSuperior(const Apariencia & ap,float out[3])` | Writes to `out` the color of the top of the sky: white or black according to the theme in black-and-white mode, the fixed color of the active preset or `fondoSuperior` if the preset is `Personalizado`. |
| `inline void fondoEfectivoInferior(const Apariencia & ap,float out[3])` | Writes to `out` the color of the bottom of the sky: white or black according to the theme in black-and-white mode, the fixed color of the active preset or `fondoInferior` if the preset is `Personalizado`. |
| `inline void fondoEfectivo(const Apariencia & ap,float out[3])` | Writes to `out` the average of the sky's effective top and bottom colors, used as a single background color. |
| `inline void colorColliderEfectivo(const Apariencia & ap,bool colorPersonalizado,const float colorPropio[4],float out[4])` | Writes to `out` the wireframe color of a collider: uses `colorPropio` if `colorPersonalizado` is true and it is not null, or the profile's global color; in black-and-white mode it forces the RGB to black (light theme) or white (dark theme), keeping the alpha. |
| `inline void colorColliderEfectivo(const Apariencia & ap,float out[4])` | Writes to `out` the global collider wireframe color, without the component's own color. |
| `inline void grillaEfectiva(const Apariencia & ap,const float componente[3],float out[3])` | Writes the grid color into `out`: the received `componente` or, in black and white mode, black with the light theme and white with the dark theme. |
| `inline void ejeContraste(const float base[3],const float grilla[3],float out[3])` | Adjusts an axis color so that its luminance differs from the grid's by at least `kContrasteEjeMin`, scaling `base` darker or lighter (maximum factor 3, components clipped to 1). If there is already enough contrast or the base is black, copies `base` unchanged. |
| `inline const char * claveRolTema(RolTema r)` | Returns the JSON key of a theme role (for example `"fondoVentana"` or `"texto"`); returns an empty string for `Count`. |
| `inline const char * claveRolEstado(RolEstado e)` | Returns the JSON key of a status role (`"error"`, `"aviso"`, `"exito"` or `"atenuado"`); returns an empty string for `Count`. |
| `inline float luminanciaRelativa(const float c[3])` | Computes the sRGB relative luminance of a color according to WCAG: clamps each component to [0, 1], linearizes it and applies the coefficients 0.2126, 0.7152 and 0.0722. |
| `inline float contraste(const float a[3],const float b[3])` | Returns the WCAG contrast ratio between two colors, `(L1 + 0.05) / (L2 + 0.05)` with L1 the higher relative luminance; the result is between 1 and 21. |
| `inline void resaltadoEfectivo(const Apariencia & ap,float out[3])` | Writes into `out` the selection highlight color: the custom color of `resaltado` or, if it is not customized, the accent; in black-and-white mode it uses black with the light theme and white with the dark theme. |
| `inline void marcadorEfectivo(const Apariencia & ap,const ColorOpcional & c,const float porDefecto[3],float out[3])` | Writes into `out` the color of a viewport marker (light or camera): that of `c` if it is customized or `porDefecto` otherwise; in black and white mode it converts it to gray by luminance. |

## [`Configuracion/AppsPorExtension.h`](../../FunshiEngineGL/src/Configuracion/AppsPorExtension.h)

### `struct AppsPorExtension::detalle::Cache`

In-memory cache of the extension → application map read from disk. Stores the path, whether the file existed, its modification date, the map, and whether the entry is valid.

### Free and internal functions

| Function | Description |
|---|---|
| `inline std::string rutaPorDefecto()` | Returns the path of the `AppsPorExtension.json` file, located in the same folder as the general configuration. |
| `inline std::string normalizarExtension(std::string ext)` | Normalizes an extension: trims spaces at the ends, prepends a dot if missing and converts it to lowercase. Returns an empty string if the input only had spaces. |
| `inline std::string recortar(std::string s)` | Returns the string without whitespace at the beginning or end. |
| `inline std::string nombreLegible(const std::string & comandoApp)` | Returns the file name of an external application's command (the last path component) to show it in the interface; if there is no file component it returns the trimmed command, and empty if the command is empty. |
| `inline std::mutex & mutexCache()` | Returns the static mutex that protects access to the application map cache. |
| `inline Cache & cache()` | Returns the single static instance of the application map cache. |
| `inline std::string resolverRuta(const std::string & ruta)` | Returns `ruta`, or the default path of `AppsPorExtension.json` if it is empty. |
| `inline std::map<std::string,std::string> cargarSinCache(const std::string & ruta)` | Reads the JSON at `ruta` without using the cache and returns the map from normalized extensions to commands; accepts entries under the `"apps"` key or at the root, and ignores values that are not text or are empty. |
| `inline std::map<std::string,std::string> leerTodos(const std::string & rutaArchivo={})` | Returns the full extension → application command map. Reuses the cache if the path, the file's existence and its modification date have not changed; otherwise, reloads from disk. Takes the cache mutex. |
| `inline std::string obtener(const std::string & extension,const std::string & rutaArchivo={})` | Returns the external application command assigned to `extension` (normalized), or an empty string if there is none, in which case the file is opened with the engine's text editor. |
| `inline void guardarMapa(const std::map<std::string,std::string> & mapa,const std::string & rutaArchivo={})` | Writes the normalized map to disk with the format `{"version": 1, "apps": {...}}` through `ConfigPersistence::escribirJson` and updates the cache with the map and the new modification date under the mutex. |
| `inline void establecer(const std::string & extension,const std::string & comandoApp,const std::string & rutaArchivo={})` | Assigns `comandoApp` to the given extension and saves the map to disk; if the command is empty it removes the entry. Does nothing if the extension is empty. |
| `inline void quitar(const std::string & extension,const std::string & rutaArchivo={})` | Removes the application assigned to the extension and saves the map; equivalent to `establecer` with an empty command. |
| `inline void invalidarCache()` | Empties the application map cache under the mutex, so that the next read reads the file again. |

## [`Configuracion/AtajosTecladoEditor.h`](../../FunshiEngineGL/src/Configuracion/AtajosTecladoEditor.h)

### `enum AccionEditor`

Enumeration of the editor actions that can be assigned to a keyboard shortcut: camera movement, cursor capture, save, undo and redo, selection, show or hide the interface, simulation control, gizmo modes and axis guides. `Total` gives the number of actions and indexes the arrays of combinations and metadata.

### `enum CategoriaAtajoEditor`

Enumeration of the categories in which the editor shortcuts are grouped in the configuration interface: `Navegacion`, `Edicion`, `Interfaz`, `Simulacion` and `Gizmo`.

### `struct CombinacionTecla`

Key combination assigned to an action: canonical key name in GLFW format without prefix (for example `"W"`, `"SPACE"`, `"F5"`, `"D1"`) and the Ctrl, Shift and Alt modifiers. A combination with no key and no modifiers is empty.

| Function | Description |
|---|---|
| `bool tieneModificadores() const` | Returns `true` if the combination includes at least one of the Ctrl, Shift or Alt modifiers. |
| `bool vacia() const` | Returns `true` if the combination has neither key nor modifiers, that is, if the action is unassigned. |
| `bool operator ==(const CombinacionTecla & o) const` | Returns `true` if both combinations have the same key and the same modifiers. |
| `bool operator !=(const CombinacionTecla & o) const` | Returns the negation of `operator==` between two combinations. |
| `std::string formatear() const` | Returns the readable text of the combination, for example `"Ctrl+Shift+S"`; the numeric keys `D0`–`D9` are shown as their digit, a modifier-only combination omits the trailing `+` and an empty one returns `"Sin asignar"`. |

### `struct MetadatoAccionEditor`

Static metadata of an editor action: JSON key, interface label, category, default combination, whether it is a continuous movement (no modifiers, evaluated while the key is held down) and whether it fires with modifiers only.

### `class MapaAtajosEditor`

Editor shortcut map: stores one `CombinacionTecla` for each `AccionEditor` and provides the table of GLFW key names and codes, the metadata of each action, default values for 3D and 2D projects, matching queries against keyboard events, and conflict detection.

| Function | Description |
|---|---|
| `MapaAtajosEditor()` | Constructor: initializes all actions with their default 3D mode combinations. |
| `static inline const std::array<std::pair<const char *,int>,85> & tablaTeclas()` | Returns the static table of 85 canonical name → GLFW key code pairs (letters, digits `D0`–`D9`, symbols, navigation keys, F1–F12, numeric keypad and `LEFT_SHIFT`). |
| `static inline std::string normalizarNombre(const std::string & raw)` | Converts the key name to uppercase and converts a lone digit into its canonical form with the `D` prefix (for example `"1"` → `"D1"`). |
| `static inline int codigoDeNombre(const std::string & nombre)` | Returns the GLFW code corresponding to the normalized key name, including left and right Shift, Control and Alt; returns -1 if the name is empty or not recognized. |
| `static inline std::string nombreDeCodigo(int codigo)` | Returns the canonical name of a GLFW key code, including the right modifiers and control or alt; returns an empty string if the code is not in the table. |
| `static inline bool esModificadorPuro(int codigo)` | Returns `true` if the GLFW code corresponds to a modifier key (left or right Shift, Control, Alt or Super; codes 340 to 347). |
| `static inline const char * nombreCategoria(CategoriaAtajoEditor cat)` | Returns the visible name of a shortcut category; `Gizmo` is shown as `"Gizmo y guias"` and an unknown value as `"General"`. |
| `static inline const std::array<MetadatoAccionEditor,kTotalAccionesEditor> & metadatos()` | Returns the static metadata table of all the editor's actions, with their JSON key, label, category and default combination (for example WASD for the camera, Ctrl+S to save and F5–F7 for the simulation). |
| `static inline const MetadatoAccionEditor & metadato(AccionEditor accion)` | Returns the metadata of the given action. |
| `static inline bool accionPorClaveJson(const std::string & clave,AccionEditor & out)` | Looks for the action whose JSON key matches `clave` and writes it to `out`. Returns `false` if none exists. |
| `static inline MapaAtajosEditor porDefecto3D()` | Returns a map with the default combinations for 3D projects. |
| `static inline MapaAtajosEditor porDefecto2D()` | Returns a map with the default combinations for 2D projects, in which forward and backward use Space and left Shift, and up and down use W and S. |
| `void restablecer(bool modo2D=false)` | Resets all actions to their default combination, in the 2D variant if `modo2D` is true. |
| `void restablecerAccion(AccionEditor accion,bool modo2D=false)` | Resets one action to its default combination; in 2D mode it swaps the camera's forward/back and up/down keys. |
| `const CombinacionTecla & obtener(AccionEditor accion) const` | Returns the combination assigned to the action. |
| `void establecer(AccionEditor accion,CombinacionTecla combinacion)` | Assigns a combination to an action applying its restrictions: for modifier-only actions it discards the key, normalizes the key name, ignores the assignment if the key is not recognized, clears the modifiers if the key ends up empty and for continuous movements always discards them. |
| `bool coincide(AccionEditor accion,int codigoGlfw,int modsGlfw) const` | Returns `true` if the key code and modifier mask of a GLFW event exactly match the action's combination; returns `false` if the action has no key. |
| `bool coincideModificadores(AccionEditor accion,bool ctrl,bool shift,bool alt) const` | Returns `true` if the action is bound only to modifiers and the received Ctrl, Shift and Alt state matches them exactly. |
| `bool coincideModificadoresGlfw(AccionEditor accion,int modsGlfw) const` | Same as `coincideModificadores`, but takes the GLFW modifier mask (`0x1` Shift, `0x2` Ctrl, `0x4` Alt). |
| `bool coincideTecla(AccionEditor accion,int codigoGlfw) const` | Returns `true` if the GLFW key code matches the action's key, without comparing modifiers; used for continuous movement actions. |
| `std::vector<AccionEditor> conflictosPara(AccionEditor accion) const` | Returns the other actions that have exactly the same combination as `accion`; the list is empty if the action is not bound. |
| `bool operator ==(const MapaAtajosEditor & o) const` | Returns `true` if both maps have the same combinations for all actions. |
| `bool operator !=(const MapaAtajosEditor & o) const` | Returns the negation of `operator==` between two shortcut maps. |

### `struct GestorPerfilesAtajosEditor`

Editor shortcut profile manager: contains the global 3D and 2D profiles, custom profiles by name and the profile assigned to each project. Resolves the active map according to the project and its dimension, and is persisted within the editor configuration.

| Function | Description |
|---|---|
| `static inline bool esReservado(const std::string & id)` | Returns `true` if the identifier is reserved: empty, `"__global_3d__"`, `"__global_2d__"` or `"__auto__"`. |
| `void restablecer()` | Resets the global profiles to their default values and removes the custom profiles and the per-project assignments. |
| `const MapaAtajosEditor & resolverParaProyecto(const std::string & nombreProyecto,bool esProyecto2D) const` | Returns the shortcut map that corresponds to the project: the assigned profile if it exists; if there is no valid assignment, the global 2D or 3D one according to `esProyecto2D`. |
| `std::string perfilAsignadoA(const std::string & nombreProyecto) const` | Returns the identifier of the profile assigned to the project, or an empty string if it has no assignment, is on automatic or the assigned custom profile does not exist. |
| `void asignarPerfilAProyecto(const std::string & nombreProyecto,const std::string & perfilId)` | Assigns a profile to a project if the profile is global or an existing custom one; with an empty identifier or `"__auto__"` it removes the assignment so that the automatic profile is used. |
| `bool crearPerfil(const std::string & nombre,const MapaAtajosEditor & base)` | Creates a custom profile with the given name and base map. Returns `false` if the name is reserved or already exists. |
| `std::string crearOAsignarPerfilParaProyecto(const std::string & nombreProyecto,bool esProyecto2D)` | Ensures that the project has its own profile named `"Proyecto: <nombre>"`, creating it as a copy of the currently resolved map if it does not exist, and assigns it to the project. Returns the profile name or an empty string if the project name is empty. |
| `bool eliminarPerfil(const std::string & nombre)` | Deletes a custom profile and removes the project assignments that used it. Returns `false` if the name is reserved or does not exist. |
| `MapaAtajosEditor * obtenerMutable(const std::string & perfilId)` | Returns a mutable pointer to the given profile (global or custom), or `nullptr` if it does not exist. |
| `const MapaAtajosEditor & obtener(const std::string & perfilId,bool fallback2D=false) const` | Returns the given profile; if it does not exist, returns the global 2D or 3D one according to `fallback2D`. |
| `void renombrarProyecto(const std::string & anterior,const std::string & nuevo)` | Moves a renamed project's profile assignment to its new name; if the project used its automatic profile `"Proyecto: <anterior>"` and the new name is free, it also renames that profile. |
| `void eliminarProyecto(const std::string & nombre)` | Removes the profile assignment of the given project. |
| `bool operator ==(const GestorPerfilesAtajosEditor & o) const` | Returns `true` if both managers have equal global profiles, custom profiles and assignments. |
| `bool operator !=(const GestorPerfilesAtajosEditor & o) const` | Returns the negation of `operator==` between two profile managers. |

## [`Configuracion/CamaraEdicion.h`](../../FunshiEngineGL/src/Configuracion/CamaraEdicion.h)

### `struct CamaraEdicion`

Persisted state of the editor viewport's free camera for a scene: whether it is configured, position, rotation as a quaternion, field of view, orthographic size and projection type (0 perspective, 1 orthographic). It is saved in the project configuration.

| Function | Description |
|---|---|
| `bool operator ==(const CamaraEdicion & o) const` | Returns `true` if both cameras have equal configuration flag, position, rotation, field of view, orthographic size and projection. |
| `bool operator !=(const CamaraEdicion & o) const` | Returns the negation of `operator==` between two `CamaraEdicion`. |

### `struct EstadoEscenaEditor`

Editor state associated with a scene: identifier of the active camera (-1 if none) and the free editing camera. `ConfigPersistence::Proyecto` stores one per scene.

| Function | Description |
|---|---|
| `bool operator ==(const EstadoEscenaEditor & o) const` | Returns `true` if both states have the same active camera and the same editing camera. |
| `bool operator !=(const EstadoEscenaEditor & o) const` | Returns the negation of `operator==` between two `EstadoEscenaEditor`. |

## [`Configuracion/ConfigPersistence.h`](../../FunshiEngineGL/src/Configuracion/ConfigPersistence.h)

### `class ConfigPersistence`

JSON serialization of the editor configuration. Defines the `General` (global configuration) and `Proyecto` (per-project configuration) structures and provides static functions to read and write them to disk, as well as to convert `Apariencia` to JSON and back.

| Function | Description |
|---|---|
| `static void escribirJson(const std::string & ruta,const nlohmann::json & j)` | Writes the JSON to `ruta` atomically, creating the parent directories; delegates to the internal `escribirJson` function. |
| `static nlohmann::json leerJson(const std::string & ruta)` | Reads the JSON from `ruta`; returns an empty object if the file is missing or not valid. |
| `static General cargarGeneral(const std::string & ruta="")` | Loads the general configuration from `ruta` or from the canonical path if it is empty, tolerating a missing or invalid file with default values. Reads the normalized language, sensitivities, volume, scale, appearance, 3D and 2D shortcut maps, custom profiles, per-project assignments and mods; if there is no `ultimoProyecto` it also reads the `menu` section. |
| `static void guardarGeneral(const General & g,const std::string & ruta="")` | Serializes the general configuration to JSON (language, sensitivities, volume, scale, appearance, 3D and 2D shortcut maps, custom profiles, per-project assignments and mods) and writes it atomically to `ruta` or to the canonical path. As the 3D map it uses `atajosEditor` when the global 3D one has the default values and `atajosEditor` does not. |
| `static Proyecto cargarProyecto(const std::string & nombreProyecto,const std::string & ruta="")` | Loads the project configuration from `ruta` or from its canonical path; if it is empty and there is no explicit path, tries `Memory/Configuracion.json`. Reads the `editor` section (gizmo, cameras, scenes, dimension, windows) and the mods, using default values for anything missing. |
| `static void guardarProyecto(const Proyecto & p,const std::string & nombreProyecto,const std::string & ruta="")` | Saves the project configuration over the existing JSON on disk, preserving unknown keys; equivalent to `guardarProyectoFusionado` without a base state. |
| `static Proyecto guardarProyectoFusionado(const Proyecto & actual,const Proyecto * base,const std::string & nombreProyecto,const std::string & ruta="")` | Writes the project configuration preserving the file's unknown keys. If it exists on disk and `base` is passed, each field takes the local value when it differs from `base` and the disk value otherwise, and the maps of scenes, windows and mods are merged by key. Returns the resulting configuration that was written. |
| `static nlohmann::json aparienciaToJson(const Apariencia & a)` | Converts an `Apariencia` to JSON with theme, black and white, accent, top and bottom sky colors, skybox preset key, fade radius, collider color and, if there are any, the `colores` object with the custom colors. |
| `static Apariencia jsonToApariencia(const nlohmann::json & j)` | Builds an `Apariencia` from JSON validating each field: if `fondoSuperior` or `fondoInferior` are missing it uses the `fondo` key, clamps the sky and collider colors to [0, 1], accepts the preset as a key or integer, limits `radioDifuminado` to the allowed range and reads the custom colors. |
| `static nlohmann::json coloresToJson(const Apariencia & a)` | Returns a JSON object with only the custom colors of the appearance (roles, statuses, highlight and markers), indexed by their key. |
| `static void jsonAColores(const nlohmann::json & j,Apariencia & a)` | Reads from the JSON object `colores` the custom colors for roles, states, highlighting and markers and sets them in `a`; ignores invalid entries. |

### `struct ConfigPersistence::General`

Global editor configuration saved in `Configuraciones/Configuracion.json`: last opened project, language, camera sensitivities, master volume, interface scale, appearance profile, shortcuts and shortcut profiles, and enabled engine mods.

### `struct ConfigPersistence::Proyecto`

Project configuration saved in `Memory/ConfiguracionProyecto.json`: cameras window, gizmo operation and space, active camera and editing camera of the open scene, per-scene state, 2D/3D dimension, open panels and enabled project mods.

## [`Configuracion/ConfigPersistence.cpp`](../../FunshiEngineGL/src/Configuracion/ConfigPersistence.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `int pidActualConfig()` | Returns the identifier of the current process (`_getpid` on Windows, `getpid` elsewhere), used to name temporary files. |
| `void escribirJson(const std::string & ruta,const nlohmann::json & j)` | Writes the JSON with 2-space indentation atomically: creates the parent directories, writes to a temporary file unique per process and sequence and renames it over `ruta`. If the rename fails, deletes the temporary file and writes directly over the target; if it cannot open the temporary file it writes nothing. |
| `nlohmann::json leerJson(const std::string & ruta)` | Reads and parses the JSON from `ruta`. Returns an empty object if the file does not exist, if the content is not an object or if parsing fails, in which case it records a diagnostic warning. |
| `void leerCamaraEdicion(const nlohmann::json & ce,CamaraEdicion & out)` | Fills `out` from the JSON object `camaraEdicion`, accepting only finite numeric values: 3-component position, 4-component rotation, field of view between 1 and 179, orthographic size greater than 0.01 and projection 0 or 1. Marks the camera as configured only if the position is valid. |
| `nlohmann::json camaraEdicionAJson(const CamaraEdicion & c)` | Converts a `CamaraEdicion` into a JSON object with `posicion`, `rotacion`, `fov`, `orthoSize` and `proyeccion`. |
| `nlohmann::json colorAJson(const ColorOpcional & c)` | Converts a `ColorOpcional` into a JSON RGBA list of four numbers. |
| `bool jsonAColor(const nlohmann::json & j,ColorOpcional & out)` | Reads a JSON color `[r,g,b]` or `[r,g,b,a]`, clamps each channel to [0, 1] and sets it as custom in `out`. Returns `false` if it is not a list of 3 or 4 finite numbers. |

## [`Configuracion/ConfigRendimiento.h`](../../FunshiEngineGL/src/Configuracion/ConfigRendimiento.h)

### `struct ConfigRendimiento`

Performance switches of a project, persisted in `Memory/Rendimiento.json`: profile, drawing options, quality, shadows and physics. It does not depend on OpenGL or GLFW, so it is used by the editor, the exported game and the CLI; it preserves unknown keys of the file when saving, and `actual()` exposes the global instance.

| Function | Description |
|---|---|
| `static const char * nombre(Perfil p)` | Returns the lowercase name of a profile (`"bajo"`, `"medio"`, `"alto"` or `"personalizado"`). |
| `static bool perfilDesdeNombre(const std::string & n,Perfil & p)` | Converts the name `n` into a `Perfil` and writes it into `p`. Returns `false` if the name is not recognized. |
| `static const char * nombre(AnimacionFueraDeCamara a)` | Returns the lowercase name of the off-camera animation mode (`"normal"`, `"reducir"` or `"pausar"`). |
| `static bool animacionDesdeNombre(const std::string & n,AnimacionFueraDeCamara & a)` | Converts the name `n` into an `AnimacionFueraDeCamara` mode and writes it to `a`. Returns `false` if the name is not recognized. |
| `void aplicarPerfil(Perfil p)` | Applies a predefined profile: adjusts the minimum pixel size, LOD bias, distance-based particles, off-camera animation, shadow distance and resolution, and enables frustum and distance culling, instancing, static batching, LOD and shadow caching. With `Personalizado` it only changes the profile; it never modifies physics. |
| `int validar()` | Clamps all values to their valid ranges: distances, sizes, LOD bias, impostor resolution (power of two between 64 and 512), impostor views (1, 4, 8 or 16), shadow resolution (power of two between 256 and 8192), physics Hz and substeps, number of layers and `noChocan` pairs sorted, in range and without repetitions. Returns the number of corrected values. |
| `nlohmann::json aJson() const` | Serializes the configuration to JSON on a copy of `original`, so that unknown keys are preserved, writing the version, profile and the `dibujado`, `calidad`, `sombras` and `fisica` groups. |
| `static ConfigRendimiento desdeJson(const nlohmann::json & j,std::string * error=nullptr)` | Builds a configuration from JSON by reading each known key with its type; values of the wrong type are ignored and the first problem is written to `error` if it is not null. Stores the JSON in `original` and finishes by calling `validar()`. |
| `static bool cargar(const std::string & ruta,ConfigRendimiento & salida,std::string * error=nullptr)` | Loads the configuration from `ruta` into `salida`. If the file does not exist it leaves the default values and returns `true`; returns `false` with the reason in `error` if it cannot be opened or the JSON is invalid. |
| `bool guardar(const std::string & ruta,std::string * error=nullptr) const` | Writes the configuration to `ruta`, creating the parent directories, through a `.tmp` file that is then renamed over the destination. Returns `false` with the reason in `error` if the write or the replacement fails. |
| `static ConfigRendimiento & actual()` | Returns the static global instance of the performance configuration used by the running engine. |

### `enum ConfigRendimiento::Perfil`

Predefined performance profile: `Bajo`, `Medio`, `Alto` or `Personalizado` (values are adjusted by hand).

### `enum ConfigRendimiento::AnimacionFueraDeCamara`

Behaviour of the animations of off-camera objects: `Normal` (always updated), `Reducir` (updated less frequently) or `Pausar`.

### `struct ConfigRendimiento::Dibujado`

Drawing options: frustum culling, distance culling and minimum pixel size culling, back-face culling, object sorting, instancing, static batching, occlusion and splitting meshes into clusters with their minimum triangle count, frustum margin and always-loaded near radius.

### `struct ConfigRendimiento::Calidad`

Quality options: levels of detail (LOD) with their bias and automatic generation, impostors for distant meshes with their threshold, per-view resolution and number of views, distance-based particle reduction, and behaviour of off-camera animations.

### `struct ConfigRendimiento::Sombras`

Shadow options: maximum distance (0 uses each light's own), reuse of static shadow maps and maximum map resolution.

### `struct ConfigRendimiento::Fisica`

Physics options: simulation frequency in Hz, maximum substeps, interpolation, body sleeping, invisible floor at y = -1, simplified hull for large `MallaCollider` instances, collision layer names (up to 32) and pairs of layers that do not collide with each other.

| Function | Description |
|---|---|
| `std::uint32_t mascaraCapa(int capa) const` | Returns the 32-bit mask of layers that `capa` collides with: starts with all active and turns off the bit of each layer that forms a pair with it in `noChocan`. |
| `bool chocan(int a,int b) const` | Returns `true` if layers `a` and `b` collide with each other according to `noChocan`. |
| `void fijarChocan(int a,int b,bool si)` | Defines whether layers `a` and `b` collide: removes the pair from `noChocan` and, if `si` is false, adds it back sorted. |

## [`Configuracion/DimensionProyecto.h`](../../FunshiEngineGL/src/Configuracion/DimensionProyecto.h)

### `enum DimensionProyecto`

Dimension of a project, chosen when it is created: `DosD` (value 2, XY plane with an orthographic camera) or `TresD` (value 3, world with depth). The integer value is what is persisted in JSON.

### Free and internal functions

| Function | Description |
|---|---|
| `inline int dimensionProyectoAEntero(DimensionProyecto d)` | Returns the persisted integer of the dimension (2 or 3). |
| `inline DimensionProyecto dimensionProyectoDesdeEntero(int valor)` | Converts the persisted integer into `DimensionProyecto`: 2 gives `DosD` and any other value `TresD`. |

## [`Configuracion/EditorConfig.h`](../../FunshiEngineGL/src/Configuracion/EditorConfig.h)

### `class EditorConfig`

In-memory editor configuration. Groups in `Datos` the general configuration and that of the active project, loads and saves them through `ConfigPersistence`, exposes as static functions the paths of `ProjectPaths` and the project management of `ProjectManager`, and converts asset paths between absolute and relative to the project's `src` folder.

| Function | Description |
|---|---|
| `static std::string directorioBaseDatos()` | Returns the `FunshiEngine-DATA` root directory; delegates to `ProjectPaths::directorioBase`. |
| `static std::string directorioProyecto(const std::string & nombreProyecto="Nuevo Proyecto")` | Returns the project's root directory, resolved from the project registry or under `Proyects/`; delegates to `ProjectPaths::directorioProyecto`. |
| `static std::string directorioMemory(const std::string & nombreProyecto="Nuevo Proyecto")` | Returns the project's `Memory` directory; delegates to `ProjectPaths::directorioMemory`. |
| `static std::string directorioSrc(const std::string & nombreProyecto="Nuevo Proyecto")` | Returns the project's `src<Proyecto>` directory, the root of the file browser; delegates to `ProjectPaths::directorioSrc`. |
| `static std::string nombreRaizSrc(const std::string & nombreProyecto="Nuevo Proyecto")` | Returns the name of the `src<Proyecto>` folder; delegates to `ProjectPaths::nombreRaizSrc`. |
| `static std::string rutaConfiguracionGeneral()` | Returns the path of `Configuraciones/Configuracion.json`; delegates to `ProjectPaths::rutaConfiguracionGeneral`. |
| `static std::string rutaConfiguracionProyecto(const std::string & nombreProyecto="Nuevo Proyecto")` | Returns the path of the project's `Memory/ConfiguracionProyecto.json`; delegates to `ProjectPaths::rutaConfiguracionProyecto`. |
| `static std::string directorioBinarios(const std::string & nombreProyecto="Nuevo Proyecto")` | Returns the project's `Memory/Binarios` directory; delegates to `ProjectPaths::directorioBinarios`. |
| `static std::string rutaScenePrefijo(const std::string & nombreProyecto="Nuevo Proyecto")` | Returns the `Memory/Binarios/Scene` prefix of the binary scene files; delegates to `ProjectPaths::rutaScenePrefijo`. |
| `static std::string rutaSceneBBDD(const std::string & nombreProyecto="Nuevo Proyecto")` | Returns the path of `Memory/Binarios/SceneBBDDObjetos.txt`; delegates to `ProjectPaths::rutaSceneBBDD`. |
| `static std::string rutaSceneDir(const std::string & nombreProyecto="Nuevo Proyecto")` | Returns the project's `Memory/Binarios/Scene/` directory; delegates to `ProjectPaths::rutaSceneDir`. |
| `static std::string rutaImguiIni(const std::string & nombreProyecto="Nuevo Proyecto")` | Returns the path of the project's `imgui.ini` within `Memory`; delegates to `ProjectPaths::rutaImguiIni`. |
| `static std::string directorioScripts(const std::string & nombreProyecto="Nuevo Proyecto")` | Returns the `Scripts` directory inside `src<Proyecto>`; delegates to `ProjectPaths::directorioScripts`. |
| `static std::string directorioExportaciones()` | Returns the `Exportaciones` directory of `FunshiEngine-DATA`; delegates to `ProjectPaths::directorioExportaciones`. |
| `static std::string directorioExportacion(const std::string & nombreExportacion)` | Returns the directory of a specific export inside `Exportaciones`; delegates to `ProjectPaths::directorioExportacion`. |
| `static std::string directorioProyects()` | Returns the `Proyects` directory of `FunshiEngine-DATA`; delegates to `ProjectPaths::directorioProyects`. |
| `static std::string directorioConfiguraciones()` | Returns the `Configuraciones` directory of `FunshiEngine-DATA`; delegates to `ProjectPaths::directorioConfiguraciones`. |
| `static void asegurarEstructuraProyecto(const std::string & nombreProyecto="Nuevo Proyecto")` | Creates the base data structure and that of the given project (`"Nuevo Proyecto"` if the name is empty) through `ProjectManager`. |
| `static void asegurarEstructuraBase()` | Creates the base structure of `FunshiEngine-DATA` without creating any project; delegates to `ProjectManager::asegurarEstructuraBase`. |
| `static bool renombrarProyecto(const std::string & viejo,const std::string & nuevo)` | Renames a project on disk; delegates to `ProjectManager::renombrarProyecto` and returns its result. |
| `static bool eliminarProyecto(const std::string & nombre)` | Deletes a project; delegates to `ProjectManager::eliminarProyecto` and returns its result. |
| `static void fijarRaizAssets(const std::string & srcRoot)` | Sets the assets root used to make saved paths relative and absolute. |
| `static void limpiarRaizAssets()` | Clears the assets root, so paths are no longer converted. |
| `static bool hayRaizAssets()` | Returns `true` if an assets root is set. |
| `static const std::string & raizAssetsFijada()` | Returns the set assets root (empty if there is none). |
| `static std::string relativizarRuta(const std::string & rutaAbsoluta)` | Converts an absolute path into one relative to the assets root if it falls under it (empty string if it matches the root); otherwise, or with no root set, returns it unchanged. |
| `static std::string absolutizarRuta(const std::string & rutaGuardada)` | Converts a saved relative path into an absolute one by prepending the assets root; returns the path unchanged if it is empty, already absolute, or no root is set. |
| `static std::string reemplazarPrefijoRuta(const std::string & ruta,const std::string & anterior,const std::string & reemplazo)` | If `ruta` falls under the prefix `anterior`, returns the path with that prefix replaced by `reemplazo`; returns an empty string if it does not fall under it, if `anterior` is empty or if both prefixes are equal. |
| `static std::string rutaPorDefecto()` | Returns the path of the general configuration, which is the one loaded when starting without arguments. |
| `static std::string directorioProyectoPorDefecto()` | Returns the `Memory` directory of the `"Nuevo Proyecto"` project. |
| `void cargar(const std::string & ruta)` | Loads the general configuration from `ruta` (or the canonical one) and then the configuration of the project that ended up active. |
| `void guardar(const std::string & ruta)` | Saves the general configuration to `ruta` and that of the active project to its canonical path. |
| `void guardarGeneral(const std::string & ruta="")` | Dumps the general fields of `Datos` into `ConfigPersistence::General` and writes them to disk immediately; if the global 3D profile has default values and `atajosEditor` does not, copies the latter into the profile. Marks the deferred save as done and records the write time. |
| `void cargarGeneral(const std::string & ruta="")` | Loads the general configuration and copies its fields into `Datos` without touching the project fields; the active project is replaced only if the file contains `ultimoProyecto`. |
| `void guardarProyecto(const std::string & nombreProyecto,const std::string & ruta="")` | Saves the project configuration merging with the disk: includes the open scene in the scene map, uses the last state read or written from that same path as the base to preserve external changes, adopts the merged result in `Datos` and records it as the new base. |
| `void cargarProyecto(const std::string & nombreProyecto,const std::string & ruta="")` | Loads the project configuration and replaces the project fields of `Datos` (without merging with the previous project). Records what was read and the path as the base for later merges. |
| `bool recargarProyectoExterno(const std::string & nombreProyecto,const std::string & ruta="")` | Rereads the project configuration from disk and adopts only the externally changed values that were not modified in the editor, merging scenes, windows and mods by key. If there is no base for that path it performs a full load. Updates the base and returns `true` if any data changed. |
| `void solicitarGuardadoGeneral(const std::string & ruta="")` | Marks the general configuration to be saved at `ruta` and tries to flush it immediately. |
| `void volcarGuardadoGeneral()` | Writes the general configuration marked for saving if at least 250 ms have passed since the last write; if nothing is marked or the interval has not elapsed, it does nothing. |
| `const Datos & datos() const` | Returns a constant reference to the configuration data. |
| `Datos & datos()` | Returns a mutable reference to the configuration data. |
| `const MapaAtajosEditor & resolverAtajosActivos() const` | Returns the active shortcut map for the current project according to its assigned profile and its 2D or 3D dimension. |
| `void restablecer()` | Resets the data to its default values and discards the project's disk baseline. |

### `struct EditorConfig::Datos`

Editor configuration data: active project, language, camera sensitivities, master volume and interface scale (general part), gizmo state, active and editing camera, open scene and per-scene state, project dimension and open panels (project part), engine and project mods, appearance and shortcuts.

### `struct EditorConfig::BaseProyectoDisco`

Copy of the project fields as they were last read from or written to disk, together with their path; it serves as the baseline for detecting what changed in the editor and what changed externally when saving or reloading.

## [`Configuracion/EditorConfig.cpp`](../../FunshiEngineGL/src/Configuracion/EditorConfig.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `std::string & raizAssets()` | Returns a reference to the static string that stores the assets root of the active project (`src<Proyecto>` folder), empty if none is set. |
| `bool esRutaAbsoluta(const std::string & ruta)` | Returns `true` if the path starts with `/` or `\` or with a drive letter followed by `:`. |

## [`Configuracion/ProjectManager.h`](../../FunshiEngineGL/src/Configuracion/ProjectManager.h)

### `class ProjectManager`

On-disk project management: creates the base structure of `FunshiEngine-DATA`, and discovers, searches, creates, renames, deletes and unlinks projects, keeping the `proyectos.json` registry and each project's `.fnep` file in sync. All its functions are static.

| Function | Description |
|---|---|
| `static void asegurarEstructuraBase()` | Creates the `Proyects`, `Configuraciones`, `Exportaciones` and `Mods` folders, moves into `Proyects` the project folders located at the data root, copies `Configuracion.json` from the root to `Configuraciones` if it is missing there, syncs `proyectos.json` with `Proyects`, and generates the `.fnep` of the valid projects that lack one. It can be called repeatedly. |
| `static std::vector<Proyecto> descubrirProyectos()` | Returns the list, sorted by name, of projects existing on disk, taken first from `proyectos.json` and then from the `Proyects` folders, without duplicates by name and discarding invalid names or those starting with a dot. |
| `static std::optional<Proyecto> buscarProyecto(const std::string & nombre)` | Looks up a project by name, resolving its folder from the registry or `Proyects`; returns `std::nullopt` if the name is invalid or the folder does not exist. |
| `static bool crearProyecto(const std::string & nombre,const std::string & ubicacionPadre=std::string ())` | Creates or completes the structure of a project (`Memory/Binarios/Scene` and `src<nombre>`) in `ubicacionPadre` or in `Proyects`, registers it in `proyectos.json` and ensures its `.fnep`. Returns `false` if the name is invalid or writing fails. |
| `static bool crearProyectoNuevo(const std::string & nombre,std::error_code & error,const std::string & ubicacionPadre=std::string ())` | Creates a new project by exclusively reserving its folder (fails if it already exists), creates `Memory/Binarios/Scene` and `src<nombre>`, registers it, generates the `.fnep` and writes a default `Rendimiento.json`. If anything fails it reverts the created folders and leaves the reason in `error` (`invalid_argument`, `file_exists` or `io_error`). |
| `static bool renombrarProyecto(const std::string & viejo,const std::string & nuevo)` | Renames the project folder within its same parent folder, together with its `src<viejo>` subfolder, updates `proyectos.json` and replaces the `.fnep` with one bearing the new name. Returns `false` if any name is invalid, the source does not exist, the destination already exists or a disk operation fails. |
| `static bool eliminarProyecto(const std::string & nombre)` | Recursively deletes the project's folder and removes it from `proyectos.json`; the operation cannot be undone. Returns `false` if the name is invalid, the folder does not exist or the deletion fails. |
| `static bool desvincularProyecto(const std::string & nombre)` | Removes the project from `proyectos.json` without deleting its folder. Returns `false` if the name is invalid or writing the registry fails. |
| `static void migrarProyectosAntiguosEn(const std::string & base,const std::string & destino)` | Moves to `destino` each subfolder of `base` whose name is a valid project name and that does not already exist in `destino`; creates `destino` if missing. |
| `static void migrarProyectosAntiguos()` | Moves to `Proyects` the project folders that are directly in the data root. |
| `static void migrarConfiguracionGlobal()` | Copies `Configuracion.json` from the data root to `Configuraciones` if it exists there and does not exist yet at the destination. |
| `static bool crearEstructuraProyecto(const std::string & nombre)` | Creates the project's `Memory/Binarios/Scene` and `src<nombre>` folders; if the project has no `SceneBBDDObjetos.txt` and one exists in `Binarios` of the data root, copies it along with its `Scene` folder. Returns `false` if it cannot create any folder. |

### `struct ProjectManager::Proyecto`

Description of a discovered project: name, path of its folder, path of its `src<nombre>` folder and whether it is valid (`Memory` and `src<nombre>` exist).

## [`Configuracion/ProjectManager.cpp`](../../FunshiEngineGL/src/Configuracion/ProjectManager.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `std::error_code makeEc()` | Returns an empty `std::error_code`. |
| `bool crearDirs(const std::string & path,std::error_code & ec)` | Creates `path` and its parent directories; returns `true` if there was no error and leaves the error in `ec`. |
| `bool existeDir(const std::string & path)` | Returns `true` if `path` exists and is a directory, without throwing exceptions. |

## [`Configuracion/ProjectPaths.h`](../../FunshiEngineGL/src/Configuracion/ProjectPaths.h)

### Free and internal functions

| Function | Description |
|---|---|
| `std::string elegirRaizDeDatos(const std::string & rutaOriginal,const std::string & rutaUsuario)` | Returns `rutaOriginal` if it is writable, otherwise `rutaUsuario` when it is non-empty and writable; if neither is, returns `rutaOriginal`. |
| `std::string directorioEjecutable()` | Returns the executable's directory with a trailing separator, or an empty string if it cannot be obtained. |
| `std::string rutaEjecutable()` | Returns the full path of the process executable (`GetModuleFileNameA` on Windows, `/proc/self/exe` on Linux), or an empty string if it cannot be obtained. |
| `std::string directorioDatosPorUsuario()` | Returns the per-user data folder `FunshiEngineGL`, or an empty string if the process has no user environment variables. |
| `void fijarNombreJuegoActual(const std::string & nombreJuego)` | Sets the active game's name, used by `directorioGuardadoJuego` when no name is passed. |
| `std::string directorioGuardadoJuego(const std::string & nombreJuego="")` | Returns the game's saved games folder: `FUNSHI_SAVE_DIR` if it is set, or `<base>/Saves/<nombre saneado>`, where the base is `FUNSHI_HOME`, `FUNSHI_DATA_DIR`, `FUNSHI_PROJECTS_DATA_DIR`, the `home` folder of a Funshi Hub installation, the per-user folder or the data root, in that order. |
| `std::string directorioFunshiHome()` | Returns the shared `FUNSHI_HOME` root of the FunshiEngine ecosystem, resolved according to the environment and the platform. |
| `std::string directorioBase()` | Returns the `FunshiEngine-DATA` root where projects, scenes and configuration live, resolved once per process. |
| `std::string directorioBaseOriginal()` | Returns the `FunshiEngine-DATA` path next to the executable, whether or not it is the chosen root. |
| `bool datosEnRutaDeUsuario()` | Returns `true` if the resolved data root differs from the location next to the executable. |
| `bool migrarDatosDesdeRutaOriginal(std::string & mensaje)` | If the data root is not the location next to the executable, copies into it the data from that location or, if it is empty, from the per-user `FunshiEngine-DATA` folder, only when the destination is empty. Returns `true` and a text for the user in `mensaje` if it copied something; returns `false` with an empty `mensaje` if there was nothing to copy, or with the error if the copy failed. |
| `bool copiarArbolSiDestinoVacio(const std::string & origen,const std::string & destino,std::string & error)` | Recursively copies `origen` into `destino` preserving symbolic links, only if `destino` does not exist or is empty. Returns `false` with an empty `error` if the target already had content, and `false` with the reason if the source is not a directory or the copy fails. |
| `std::string directorioProyects()` | Returns the `Proyects` folder inside the data root. |
| `std::string directorioConfiguraciones()` | Returns the `Configuraciones` folder inside the data root. |
| `std::string directorioExportaciones()` | Returns the `Exportaciones` folder inside the data root. |
| `std::string directorioToolchains()` | Returns the `Toolchains` folder inside the data root, where the downloaded build tools are stored. |
| `std::string rutaRegistroProyectos()` | Returns the path of the project registry `proyectos.json` within `Proyects`. |
| `std::string directorioProyectoEn(const std::string & ubicacionPadre,const std::string & nombreProyecto)` | Returns the `<ubicacionPadre>/<nombre>` folder of a project, or `Proyects/<nombre>` if the location is empty or cannot be normalized; uses `"Nuevo Proyecto"` if the name is empty. |
| `std::string directorioProyecto(const std::string & nombreProyecto)` | Returns the project folder registered in `proyectos.json` or, if it is not registered, `Proyects/<nombre>`; uses `"Nuevo Proyecto"` if the name is empty. |
| `std::string directorioMemory(const std::string & nombreProyecto)` | Returns the project's `Memory` folder, which contains its configuration, scenes and indices. |
| `std::string directorioBinarios(const std::string & nombreProyecto)` | Returns the project's `Memory/Binarios` folder. |
| `std::string nombreRaizSrc(const std::string & nombreProyecto)` | Returns the name of the project's assets folder, `src<nombre>`, using `"Nuevo Proyecto"` if the name is empty. |
| `std::string directorioSrc(const std::string & nombreProyecto)` | Returns the project's `src<nombre>` assets folder, the root of the file browser. |
| `std::string directorioScripts(const std::string & nombreProyecto)` | Returns the `Scripts` folder inside the project's assets folder. |
| `std::string rutaConfiguracionGeneral()` | Returns the path of the general configuration `Configuraciones/Configuracion.json`. |
| `std::string rutaConfiguracionProyecto(const std::string & nombreProyecto)` | Returns the path of the project configuration `Memory/ConfiguracionProyecto.json`. |
| `std::string rutaScenePrefijo(const std::string & nombreProyecto)` | Returns the `Memory/Binarios/Scene` prefix of the project's binary scene files. |
| `std::string rutaSceneBBDD(const std::string & nombreProyecto)` | Returns the path of the project's `Memory/Binarios/SceneBBDDObjetos.txt`. |
| `std::string rutaSceneDir(const std::string & nombreProyecto)` | Returns the project's `Memory/Binarios/Scene/` folder, with a trailing separator. |
| `std::string rutaIndiceEscenas(const std::string & nombreProyecto)` | Returns the path of the project's scene index `Memory/Escenas.json`. |
| `std::string rutaEscena(const std::string & nombreProyecto,const std::string & prefijoRelativo)` | Returns the absolute path of a scene from its prefix relative to the project's `Memory` folder. |
| `std::string rutaImguiIni(const std::string & nombreProyecto)` | Returns the path of the project's `imgui.ini` within `Memory`. |
| `std::string directorioExportacion(const std::string & nombreExportacion)` | Returns the folder of a specific export inside `Exportaciones`. |
| `bool esNombreValido(const std::string & nombre)` | Returns `true` if the name is not empty, does not contain `/ \ : * ? " < > \|` and is not a reserved name. |
| `std::string directorioMods()` | Returns the engine's global mods folder, `Mods`, inside the data root. |
| `std::string directorioModsProyecto(const std::string & nombreProyecto)` | Returns the project's `Mods` folder. |

## [`Configuracion/ProjectPaths.cpp`](../../FunshiEngineGL/src/Configuracion/ProjectPaths.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `std::string exeDir()` | Returns the executable's directory with a trailing separator, obtained with `GetModuleFileNameA` on Windows or `/proc/self/exe` on Linux; returns an empty string if it cannot be determined. |
| `bool esReservado(const std::string & nombre)` | Returns `true` if the name matches a reserved folder or file of the data root (`Proyects`, `Configuraciones`, `Exportaciones`, `Binarios`, `Memory`, `Mods`, `cache`, `Toolchains`, `logs`, among others) or starts with `src` followed by more characters. |
| `std::string directorioDatosUsuario()` | Returns the per-user data folder `FunshiEngineGL`: under `%APPDATA%` on Windows, or under `$XDG_DATA_HOME` or `~/.local/share` on Linux; empty if there are no user environment variables. |
| `std::string funshiHomeResuelto()` | Resolves the `FUNSHI_HOME` root: the environment variable if set (normalized to absolute), the `home` folder of a version installed by Funshi Hub if the executable is in `<version>/motor` next to `version.json`, or `FunshiEngine` under `%LOCALAPPDATA%`/`%APPDATA%` on Windows or `$XDG_DATA_HOME`/`~/.local/share` on Linux. |
| `bool modoPortableActivado()` | Returns `true` if the marker file `.funshi-portable` exists next to the executable. |
| `bool esEscribible(const std::string & dir)` | Checks whether `dir` is writable: creates the directory if missing, creates and deletes a test file. Returns `false` if any step fails. |
| `std::string baseOriginal()` | Returns the `FunshiEngine-DATA` path next to the executable, or relative to the working directory if the executable's directory is not known. |
| `std::string normalizarRutaAbsoluta(const std::string & ruta)` | Converts the path into an absolute, lexically normalized one; if it is empty or the conversion fails, returns it unchanged. |
| `std::string baseResuelta()` | Resolves only once per process the `FunshiEngine-DATA` root in this order: `FUNSHI_DATA_DIR` or `FUNSHI_PROJECTS_DATA_DIR`, `FUNSHI_HOME/FunshiEngine-DATA` if the variable is defined, the folder next to the executable in portable mode, the ecosystem root if it is writable and, finally, the folder next to the executable or the per-user folder depending on which is writable. |
| `std::string & nombreJuegoGuardado()` | Returns a reference to the static string with the name of the active game used for the save folder. |
| `std::string sanitizarNombreGuardado(const std::string & texto)` | Sanitizes a name for use as a save folder: keeps letters, digits, `-` and `_`, converts spaces and dots into `_` and discards the rest. Returns `"Juego"` if the result is empty. |

## [`Configuracion/Proyecto/ArchivoProyecto.h`](../../FunshiEngineGL/src/Configuracion/Proyecto/ArchivoProyecto.h)

### `struct ArchivoProyecto::Datos`

Contents of a `.fnep` project file: project name, format version and version of the engine that wrote it.

### Free and internal functions

| Function | Description |
|---|---|
| `std::string rutaDe(const std::string & nombreProyecto)` | Returns the path of the project's `.fnep` file: `<carpeta del proyecto>/<nombre>.fnep`. |
| `bool escribir(const std::string & ruta,const Datos & datos,std::string & error)` | Writes a `.fnep` to `ruta` with `formato`, `version`, `nombre` and `motor` (the current engine version if `datos.motor` is empty), through a `.tmp` renamed over the target. Returns `false` with the reason in `error` if the write or the replacement fails. |
| `std::optional<Datos> leer(const std::string & ruta,std::string & error)` | Reads and validates an `.fnep`: it must exist, not exceed the maximum size, be JSON with `formato` equal to `"fnep"`, a supported version and a valid project name. Returns the data or `std::nullopt` with the reason in `error`. |
| `bool asegurar(const std::string & nombreProyecto,std::string & error)` | Creates the project's `.fnep` if it does not exist yet. Returns `true` if it already existed or was written, and `false` with the reason in `error` if the project folder does not exist or the write fails. |
| `std::optional<std::string> resolverApertura(const std::string & rutaFnep,std::string & error)` | Validates a `.fnep` to be opened: reads it, checks that its folder has `Memory` and `src<nombre>` and that no other project with the same name is registered in another existing folder, and records the location in `proyectos.json`. Returns the project name or `std::nullopt` with the reason in `error`. |

## [`Configuracion/Proyecto/ArchivoProyecto.cpp`](../../FunshiEngineGL/src/Configuracion/Proyecto/ArchivoProyecto.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `bool mismaRuta(const fs::path & a,const fs::path & b)` | Returns `true` if two paths point to the same place by comparing their canonical forms (`weakly_canonical`); if they cannot be canonicalized, compares their lexically normalized forms. |

## [`Configuracion/Proyecto/ImportarProyecto.h`](../../FunshiEngineGL/src/Configuracion/Proyecto/ImportarProyecto.h)

### `enum ImportarProyecto::Problema`

Result of analyzing or importing a project: `Ninguno`, `NoExiste` (the path does not exist), `NoEsProyecto` (`Memory` and `src<Nombre>` are missing), `YaEstaEnProyectos`, `NombreInvalido`, `NombreRepetido` or `ErrorCopia` (disk failure while copying or renaming).

### `struct ImportarProyecto::Origen`

Source project analyzed for import or linking: detected problem, normalized folder, project name (that of its `src<Nombre>` folder) and engine version stated in its `.fnep`, if any.

| Function | Description |
|---|---|
| `bool valido() const` | Returns `true` if the analysis found no problem. |

### Free and internal functions

| Function | Description |
|---|---|
| `Origen analizar(const std::string & ruta,const std::string & raizProyectos)` | Analyzes a project folder or its `.fnep`: checks that it exists, takes the name of the folder or of the `.fnep` depending on which one has `src<Nombre>` and `Memory`, and flags `YaEstaEnProyectos` if it is inside `raizProyectos`. Returns the `Origen` with the problem found. |
| `Origen analizar(const std::string & ruta)` | Analyzes the given folder or `.fnep` using the `Proyects` folder of the data root as the projects root. |
| `Origen analizarParaRegistro(const std::string & ruta,const std::string & rutaRegistro=std::string ())` | Analyzes the folder without checking the projects root and flags `YaEstaEnProyectos` if that folder is already registered in the `rutaRegistro` registry. |
| `Problema validarNombre(const std::string & nombre,const std::string & raizProyectos)` | Validates the destination name of an import: `NombreInvalido` if it is not valid or starts with a dot, `NombreRepetido` if an entry with that name already exists in `raizProyectos`, and `Ninguno` otherwise. |
| `Problema importar(const Origen & origen,const std::string & nombreDestino,const std::string & raizProyectos)` | Imports a copy of the project into `raizProyectos`: copies the folder to a hidden temporary folder (links are copied as links), renames `src<Origen>` if the name changes, leaves a single `.fnep` with the destination name and only at the end renames it to the destination. On any failure it deletes the temporary folder and returns the problem. |
| `Problema importar(const Origen & origen,const std::string & nombreDestino)` | Imports a copy of the project with the given name into `Proyects` and registers it in `proyectos.json`; delegates to `importarEn`. |
| `Problema importarEn(const Origen & origen,const std::string & nombreDestino,const std::string & ubicacionDestino,const std::string & rutaRegistro=std::string ())` | Imports a copy of the project into `ubicacionDestino` (or into `Proyects` if it is empty) and registers it in the `rutaRegistro` registry. Returns `NombreRepetido` if there is already a project registered with that name in an existing folder, or the problem with the copy or the registry. |
| `Problema vincular(const Origen & origen,const std::string & nombreDestino,const std::string & rutaRegistro=std::string ())` | Registers the project at its current location without copying it; if the destination name differs, renames `src<Nombre>` in place and replaces the `.fnep`. Returns `YaEstaEnProyectos` if the folder is already registered, `NombreRepetido` if the name is taken, or `ErrorCopia` if a disk operation fails. |

## [`Configuracion/Proyecto/ImportarProyecto.cpp`](../../FunshiEngineGL/src/Configuracion/Proyecto/ImportarProyecto.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `bool esDirectorio(const fs::path & p)` | Returns `true` if the path is an existing directory, without throwing exceptions. |
| `bool tieneEstructura(const fs::path & carpeta,const std::string & nombre)` | Returns `true` if the name is not empty and the folder contains the `Memory` and `src<nombre>` subfolders. |
| `fs::path normalizada(const fs::path & p)` | Returns the canonical path (`weakly_canonical`) or, if it fails, the lexically normalized absolute one. |
| `bool estaDentroDe(const fs::path & p,const fs::path & raiz)` | Returns `true` if path `p`, normalized, is inside `raiz` or equals it, comparing component by component. |
| `bool leerFnep(const fs::path & carpeta,ArchivoProyecto::Datos & datos)` | Searches the folder for a readable `.fnep`, first `<nombre de carpeta>.fnep` and then any other with that extension, and leaves its content in `datos`. Returns `false` if it does not find any valid one. |
| `void borrarSinError(const fs::path & p)` | Recursively deletes the path, ignoring any error. |

## [`Configuracion/Proyecto/RegistroProyectos.h`](../../FunshiEngineGL/src/Configuracion/Proyecto/RegistroProyectos.h)

### `struct RegistroProyectos::Entrada`

Entry of the project registry: name, normalized path of its folder and timestamp in milliseconds of the last opening or creation (0 if it was never opened from the editor).

### Free and internal functions

| Function | Description |
|---|---|
| `std::string rutaPorDefecto()` | Returns the default path of the registry, `Proyects/proyectos.json`. |
| `std::string normalizarRuta(const std::string & ruta)` | Normalizes a path for comparing and storing it: canonical form or, if it fails, lexically normalized absolute form, without a trailing separator. Returns an empty string if the input is empty. |
| `bool mismosNombres(const std::string & a,const std::string & b)` | Compares two project names: case-insensitively on Windows and exactly elsewhere. |
| `bool mismasRutas(const std::string & a,const std::string & b)` | Returns `true` if two normalized paths match (case-insensitively on Windows); returns `false` if either ends up empty. |
| `std::vector<Entrada> leer(const std::string & rutaArchivo=std::string ())` | Returns the entries of the project registry, using the cache when the file has not changed. |
| `bool guardar(const std::vector<Entrada> & entradas,std::string & error,const std::string & rutaArchivo=std::string ())` | Writes the registry atomically (temporary file and rename), discarding invalid entries, normalizing paths, removing duplicates by name and sorting by name, and updates the cache under the mutex. Returns `false` with the reason in `error` if it cannot create the folder, write or replace the file. |
| `std::optional<std::string> buscarRuta(const std::string & nombre,const std::string & rutaArchivo=std::string ())` | Returns the registered path of the project with that name, or `std::nullopt` if the name is empty or not registered. |
| `std::optional<Entrada> buscarPorRuta(const std::string & rutaCarpeta,const std::string & rutaArchivo=std::string ())` | Returns the entry whose directory matches `rutaCarpeta`, or `std::nullopt` if there is none. |
| `bool registrar(const std::string & nombre,const std::string & rutaCarpeta,std::string & error,const std::string & rutaArchivo=std::string ())` | Adds or updates the project entry with the normalized path and saves the registry; if it was already identical and the file exists, it does not write. Returns `false` with the reason in `error` if the name or path is invalid or the write fails. |
| `bool eliminar(const std::string & nombre,std::string & error,const std::string & rutaArchivo=std::string ())` | Removes the entry with that name from the registry and saves it. Returns `true` without writing if the name is empty or was not registered. |
| `bool renombrar(const std::string & viejo,const std::string & nuevo,const std::string & rutaNueva,std::string & error,const std::string & rutaArchivo=std::string ())` | Changes the name and path of entry `viejo` to `nuevo` and `rutaNueva` (or adds the entry if it did not exist) and saves the registry. Returns `false` if the parameters are invalid or the write fails. |
| `bool sincronizarConCarpeta(const std::string & raizProyects,std::string & error,const std::string & rutaArchivo=std::string ())` | Adds to the registry the subfolders of `raizProyects` with a valid name that are not registered and saves it if there were changes or if the file did not exist. Returns `false` with the reason in `error` if the write fails. |
| `bool marcarAcceso(const std::string & nombre,std::string & error,const std::string & rutaArchivo=std::string ())` | Marks the project as opened now with a timestamp strictly greater than any other in the registry; if it is not registered and the default registry is used, adds it if its folder exists. Returns `false` if the name is invalid, the project is not found or the write fails. |
| `std::vector<std::string> recientes(std::size_t limite=4,const std::string & priorizado=std::string (),const std::string & rutaArchivo=std::string ())` | Returns up to `limite` names of projects ever opened, sorted from the most recent access to the oldest; if `priorizado` is registered it appears first. |
| `void invalidarCache()` | Empties the registry cache under the mutex to force a new read of the file. |

## [`Configuracion/Proyecto/RegistroProyectos.cpp`](../../FunshiEngineGL/src/Configuracion/Proyecto/RegistroProyectos.cpp)

### `struct RegistroProyectos::(anonymous)::CacheArchivo`

In-memory cache of the project registry: file path, whether it existed, modification date, size, entries read and validity.

### Free and internal functions

| Function | Description |
|---|---|
| `std::mutex & mutexCache()` | Returns the static mutex that protects the project registry cache. |
| `CacheArchivo & cache()` | Returns the single static instance of the project registry cache. |
| `std::string resolverRutaArchivo(const std::string & rutaArchivo)` | Returns `rutaArchivo`, or the default path of `proyectos.json` if it is empty. |
| `std::string quitarBarraFinal(std::string s)` | Removes trailing `/` and `\` separators from a path, preserving the root (`/` or, on Windows, `C:\`). |
| `std::vector<Entrada> parsearDesdeDisco(const std::string & ruta)` | Reads `proyectos.json` without cache: validates format and version and returns the entries with a valid name and normalized path, merging duplicates by name (keeps the last path and the greatest `ultimoAcceso`), sorted by name. Returns an empty list if the file is missing or invalid. |
| `std::vector<Entrada> leerConCache(const std::string & rutaArchivo)` | Returns the registry entries using the cache if the path, the existence, the modification date and the size of the file have not changed; otherwise, reads it again. Takes the cache mutex. |

## [`Configuracion/ProyectoInicial.h`](../../FunshiEngineGL/src/Configuracion/ProyectoInicial.h)

### `struct ProyectoInicial::Resolucion`

Result of deciding the initial project when the editor starts: name of the project to open (empty if the menu for choosing or creating one must be shown) and whether it is the first start (the general configuration does not exist).

### Free and internal functions

| Function | Description |
|---|---|
| `inline Resolucion resolver(const std::string & nombrePersistido,const std::string & proyectoCLI,bool hayConfigGeneral)` | Decides the initial project: if a project was passed on the command line it uses it and discards the first launch; otherwise it leaves the name empty so that the menu is shown, without using `nombrePersistido`. Marks a first launch when there is no general configuration. |

## [`Configuracion/RutasLog.h`](../../FunshiEngineGL/src/Configuracion/RutasLog.h)

### Free and internal functions

| Function | Description |
|---|---|
| `inline std::vector<std::string> candidatas(const std::string & raizDatos,const std::string & dirEjecutable,const std::string & dirTemp)` | Returns, in order and without duplicates, the candidate `logs` folders for writing logs: under the data root, under the executable's directory and under `<dirTemp>/FunshiEngineGL`, omitting empty bases. |

## [`Configuracion/TemasGuardados.h`](../../FunshiEngineGL/src/Configuracion/TemasGuardados.h)

### `struct TemasGuardados::Tema`

Appearance theme saved by the user: display name and associated `Apariencia` profile.

### Free and internal functions

| Function | Description |
|---|---|
| `std::string carpetaPorDefecto()` | Returns the default folder for saved themes, `Configuraciones/Temas`. |
| `std::string nombreArchivo(const std::string & nombre)` | Converts a theme's name into a file name `<nombre>.json`, removing control characters and those invalid in paths and trimming spaces and dots from the ends. Returns an empty string if nothing remains. |
| `nlohmann::json aJson(const std::string & nombre,const Apariencia & ap)` | Serializes a theme to JSON with `version`, `nombre` and `apariencia` (in the same format as the general configuration, without `radioDifuminado`). |
| `bool desdeJson(const nlohmann::json & j,const Apariencia & base,Tema & out,std::string & error)` | Builds a theme from JSON: requires an integer version not greater than the supported one and an `apariencia` object. Missing fields take the value from `base`, custom colors are replaced as a whole and `radioDifuminado` is kept from `base`. Returns `false` with the reason in `error` if the JSON is not valid. |
| `std::vector<Tema> listar(const std::string & carpeta,const Apariencia & base)` | Returns the readable `.json` themes of the folder, sorted by name; those without a name take the file's name and invalid ones are skipped. |
| `bool guardar(const std::string & carpeta,const std::string & nombre,const Apariencia & ap,std::string & error)` | Saves the appearance as a theme to `<carpeta>/<nombre>.json`. Returns `false` with the reason in `error` if the name ends up empty or the write fails. |
| `bool eliminar(const std::string & carpeta,const std::string & nombre)` | Deletes the theme file with that name in the folder. Returns `true` only if the file existed and was removed. |
| `bool exportar(const std::string & ruta,const std::string & nombre,const Apariencia & ap,std::string & error)` | Writes the appearance as a theme to the given path to share it. Returns `false` with the reason in `error` if the write fails. |
| `bool importar(const std::string & ruta,const Apariencia & base,Tema & out,std::string & error)` | Reads a theme from the given path, filling in missing fields with `base`. Returns `false` with the reason in `error` if it cannot be read or is not a valid theme. |

## [`Configuracion/TemasGuardados.cpp`](../../FunshiEngineGL/src/Configuracion/TemasGuardados.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `bool escribir(const std::string & ruta,const nlohmann::json & j,std::string & error)` | Writes the JSON with 2-space indentation to `ruta`, creating the parent directories. Returns `false` with the reason in `error` if it cannot open or write the file. |
| `bool leer(const std::string & ruta,nlohmann::json & j,std::string & error)` | Reads and parses the JSON from `ruta` into `j`. Returns `false` with the reason in `error` if it cannot open the file or the content is not valid JSON. |

## [`Configuracion/UbicacionMotor.h`](../../FunshiEngineGL/src/Configuracion/UbicacionMotor.h)

### `struct UbicacionMotor::Datos`

Editor location published for other tools: `FunshiEngine-DATA` root and executable path.

### `struct UbicacionMotor::RegistroHerramienta`

Record of a FunshiEngine ecosystem tool saved in `registry/<tool>.json`: identifier (`engine`, `cli`, `assets`, `ai` or `mcp`), version, executable, data root, launch command with its arguments, and transport (for example `stdio`).

### Free and internal functions

| Function | Description |
|---|---|
| `std::string archivoPorDefecto()` | Returns the path of `ubicacion-motor.json` in the per-user data folder, or an empty string if there is no user folder. |
| `std::string directorioRegistro()` | Returns the `registry` folder inside `FUNSHI_HOME`, or an empty string if it cannot be resolved. |
| `std::string archivoRegistroHerramienta(const std::string & tool)` | Returns the path `registry/<tool>.json` of a tool's registry entry, or an empty string if the name is empty or there is no registry folder. |
| `bool anotar(const std::string & archivo,const Datos & datos,std::string & error)` | Atomically writes to `archivo` the version, the normalized data root and the executable. Returns `false` with the reason in `error` if the file or the root is missing, or if the write fails. |
| `bool leer(const std::string & archivo,Datos & datos)` | Reads the editor's location accepting the keys `dataDir` or `raizDatos` and `executable` or `ejecutable`. Returns `false` if the file does not exist, is not a JSON object, has no root or the root is not an existing directory; in that case it does not modify `datos`. |
| `bool anotarHerramienta(const std::string & archivo,const RegistroHerramienta & reg,std::string & error)` | Atomically writes the tool's registry entry with `schemaVersion`, `tool` and the non-empty optional fields (`version`, `executable`, `dataDir`, `command`, `args`, `transport`). Returns `false` with the reason in `error` if the file or the tool is missing, or if the write fails. |
| `bool leerHerramienta(const std::string & archivo,RegistroHerramienta & reg)` | Reads a tool record; requires the `tool` key and takes the other fields if they have the expected type. Returns `false` without modifying `reg` if the file does not exist or is not valid. |
| `bool anotarEsteProceso(std::string & error)` | Publishes the location of the current process: writes `registry/engine.json` with version, executable and data root, and `ubicacion-motor.json` in the per-user folder. Returns `true` if at least one write succeeded; otherwise it leaves the error in `error`. |

## [`Configuracion/UbicacionMotor.cpp`](../../FunshiEngineGL/src/Configuracion/UbicacionMotor.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `bool escribirJsonAtomico(const std::string & archivo,const nlohmann::json & j,std::string & error)` | Writes the JSON to `archivo` atomically: creates the parent directories, writes to a `.tmp` and renames it; if the rename fails, deletes the target and retries. Returns `false` with the reason in `error` on failure. |
