# DocuTecnicoBugs — Technical Log of Bugs Caused by Tool Limitations

[Español](DocuTecnicoBugs.md) · **English** · [Português](DocuTecnicoBugs.pt.md) · [Русский](DocuTecnicoBugs.ru.md) · [Deutsch](DocuTecnicoBugs.de.md) · [日本語](DocuTecnicoBugs.ja.md)

> **Purpose**: Document bugs whose origin is not a logic error in the code, but a **limitation, non-obvious behavior or latency of an external tool** (filesystem, compiler, graphics API, dependency, OS, etc.). It helps agents (and humans) recognize the pattern, apply the known mitigation and avoid re-investigating what is already solved.

---

## 1. First concept: **Deferred Cache Invalidation due to Filesystem `mtime` Latency**

### 1.1 Problem Description
When a file or folder is deleted through `std::filesystem::remove/remove_all`, the **`mtime` (modification time) of the parent directory is not updated immediately** on certain filesystems / OSes / configurations. This breaks the invalidation of caches that rely on comparing `mtime` to decide whether to re-read the directory.

### 1.2 Symptoms
- The UI **does not refresh after the first deletion** (the "ghost" item stays visible).
- The item disappears **when switching windows**, **when creating another file**, or **when forcing a manual rescan** (actions that update the `mtime` or invalidate the cache some other way).
- There is no error in the console; the delete operation **did succeed on disk**.

### 1.3 Root Cause
```cpp
// Lógica de cache típica (vulnerable):
const auto mtime = FileManager::mtimeDirectorio(path);
if (path != cacheCarpeta || mtime != cacheMtime) {
    // Re-lee directorio
} else {
    // Usa cache ANTIGUO → muestra entrada borrada
}
```
`std::filesystem::last_write_time(dir)` can return the value **from before the deletion** for an undetermined window of time (ms to seconds depending on FS/OS).

### 1.4 Canonical Solution (Pattern R7 — Explicit Invalidation)
**Force the cache invalidation right after the mutating operation**, before reading again:

```cpp
// En contentGUI() / equivalente, ANTES de recorrer()/re-leer:
if (!archivoAEliminarConfirmado.empty()) {
    fileManager->eliminarArchivo(archivoAEliminarConfirmado);
    // >>> INVALIDACIÓN EXPLÍCITA <<<
    cacheCarpeta.clear();
    cacheMtime = std::filesystem::file_time_type{}; // epoch = "nunca visto"
    archivoAEliminarConfirmado.clear();
}
if (!carpetaAEliminarGridConfirmada.empty()) {
    if (fileManager->eliminarCarpeta(carpetaAEliminarGridConfirmada)) {
        sel->contadorCambios++; // rescanea árbol
    }
    // >>> INVALIDACIÓN EXPLÍCITA <<<
    cacheCarpeta.clear();
    cacheMtime = std::filesystem::file_time_type{};
    carpetaAEliminarGridConfirmada.clear();
}

recorrer(destFolder); // Ahora SÍ re-lee porque cache inválido
```

**Key**: the invalidation is **synchronous, deterministic and does not depend on the FS**.

---

## 2. Log of Known Instances of the first concept

| # | Location | Operation | Tool/FS | Fix Applied | Commit |
|---|-----------|-----------|----------------|--------------|--------|
| 1 | `ContentFolderInterface::contentGUI()` | Delete file (grid) | `std::filesystem` / NTFS / MSYS2 | Manual invalidation `cacheCarpeta.clear()` + `cacheMtime = {}` | `feat(gui): eliminar archivos y carpetas desde el grid del explorador` |
| 2 | `ContentFolderInterface::contentGUI()` | Delete folder (grid) | Same | Same + `contadorCambios++` for the tree | Same |
| 3 | `TreeFilesInterface::contentGUI()` | Delete folder (tree) | Same | Already used pattern R7: deferred `carpetaAEliminar` + rescan through `contadorCambios` | Pre-existing |
| 4 | `SoltarEnCarpeta.h` + `ContentFolderInterface` | **Drop between panels** (grid → tree / grid → grid in a different folder) | `std::filesystem` / NTFS / MSYS2 | Always `contadorCambios++` (file or folder) + explicit invalidation of the source **and** destination grid caches (`cacheCarpeta.clear(); cacheMtime = {}`) | `fix(explorador): invalidar cache grid al mover entre paneles` |
| 5 | `ContentFolderInterface::initGUI()` ("Copy Exist File" menu) | Copy a system file into the visible folder | `std::filesystem` / NTFS / MSYS2 | Explicit invalidation of the grid cache (`invalidarCache()`) after the copy | `feat(explorador): arrastrar y pegar archivos del sistema` |
| 6 | `ContentFolderInterface::contentGUI()` | Import system files (dragged onto the window or pasted with Ctrl+V) | Same | `ImportarArchivos::pegar` + explicit `invalidarCache()`; `contadorCambios++` only if folders were copied (files do not show up in the tree) | Same |

> **Note**: `TreeFilesInterface` **did not have this bug** because its R7 pattern already forced `contadorCambios++` → `refrescarArbol()` → a full rebuild of the tree (which does not use the directory `mtime`). The bug appeared when the logic was replicated in `ContentFolderInterface` **without porting the explicit invalidation of the grid cache**.

---

## 3. Guide for Agents: How to Document a New Bug of This Class

### 3.1 When This Template Applies
Use it when the bug meets **ALL** of these conditions:
- [ ] The operation **does work** (file deleted, compile OK, draw call sent, etc.).
- [ ] The failure is **visible/latent**: the UI, test or log shows stale state.
- [ ] The state corrects itself **only** when an external refresh is forced (focus change, resize, new operation, timer).
- [ ] The cause is **latency or eventual consistency of an external API** (FS, GPU driver, compiler, JNI, etc.), not our own logic.

### 3.2 Entry Format (Append to the end of the table in §2)

```markdown
| N | <Archivo::Método> | <Operación> | <Herramienta/FS/SO> | <Fix> | <Commit/PR> |
```

### 3.3 Mitigation Checklist (Apply Before Closing)
- [ ] **Identify the cache/intermediate state** that holds the stale data.
- [ ] **Explicitly invalidate** that cache **right after the mutating operation**, in the same frame / execution context.
- [ ] **Do not rely on `mtime`, timestamps, callbacks, events or polling** of the external tool for critical invalidation.
- [ ] **Test**: operation → visual check/assert in the same frame → no extra user action.
- [ ] **Document** it in this file (§2) with pattern, location and fix.

---

## 4. Related Patterns (For Cross-Reference)

| Pattern | Description | Where It Lives |
|--------|-------------|------------|
| **R7 — Deferred Deletion with Confirmation** | Queue the path → a modal confirms → delete outside the traversal / in the next safe phase | `TreeFilesInterface`, `ContentFolderInterface` |
| **Directory `mtime` Cache (R5)** | Re-reads only if the path or `mtime` changed; vulnerable to FS latency | `ContentFolderInterface::recorrer()` |
| **Explicit Post-Mutation Invalidation** | `cache.clear(); timestamp = {};` after `remove/remove_all/write` | **This document** |
| **Change Counter (`contadorCambios`)** | A simple signal to force a rescan of complex structures (trees) | `FileSelection`, `TreeFilesInterface` |
| **R8 — Resolve the Path and Test the Write** | Do not assume the destination is writable: test by creating and deleting a file; if it fails, use the user's data folder and warn | `ProjectPaths::directorioBase()` (see §6.4) |
| **R9 — Structured text with seeking in binary mode** | If the reader does `seekg(tellg())` to re-read (look-ahead/peek), open in **binary** and normalize the lines (trim `\r`): in text mode the Windows CRT translates CRLF and the offsets stop being exact bytes | `SceneSerializer::load()` + `getlineLimpio()` (see §7.4) |
| **R10 — The encoding flag travels with the data** | If an API accepts a block/string whose encoding depends on a flag (`CREATE_UNICODE_ENVIRONMENT`), the flag is decided **inside** the function that receives the data, never by the caller | `Proceso::lanzar()` (see §8.4) |
| **R11 — The artifact's freshness rules, not the requester's state** | Before rewriting an output, decide by the **file** times (it exists and is not older than its source); a `.dll` loaded in the process cannot be rewritten on Windows | `BackendCpp::compilarYCargar()` (see §9.4) |
| **R12 — Whoever draws owns their VAO** | In a core context every `glDraw*` needs a bound VAO, even if the pass reads no attributes (`gl_VertexID`); the backend creates and binds the VAO, not the caller | `OpenGL3Backend::drawFullscreenTriangle()` (see §10.4) |
| **R13 — Every engine folder in the data root is a reserved name** | A compatibility migration that moves "whatever is in the root" also takes the engine's folders; they have to be declared reserved when the folder is created, not later | `ProjectPaths::esReservado()` (see §11.4) |
| **R14 — A baked value is a hint, not a truth** | What CMake bakes in (compiler, header and toolchain paths) belongs to the machine that built it: check that it exists before using it, leave an environment override that wins, look for the tool on the machine and degrade to a name the PATH resolves | `BackendCpp::compilador()`, `vcvars64EnRaices()` (see §12.4) |
| **R15 — The native separator rules when comparing paths** | Whoever builds a path with `std::filesystem` (or with `PATH_SEP`) produces their platform's separator: on Windows, `base / "logs"` is `\logs`, not `/logs`. A test that compares against a literal with `/` only passes on Linux; compare against `(fs::path(base) / ...).string()` or redo the computation with the same tool as the code under test | `tests/EditorConfigTests.cpp` (`RutasLog::candidatas` and `relativizarRuta` block) |
| **R16 — `mtime` resolution depends on the toolchain, not the FS** | NTFS records the mtime with 100ns precision, but reading `std::filesystem::last_write_time` in MinGW's CRT comes from `stat` (1 second) and its setter does not apply to directories: a creation within the same second as the saved stamp is not observable there, while with MSVC (FILETIME) it is. Whoever compares mtimes to decide (polling, cache invalidation, hot reload) must not depend on sub-seconds, and a test that exercises that comparison must make the change visible at both granularities or acknowledge the limitation | `FileSystemWatcher` (polling fallback), `tests/FileManagerTests.cpp` (polling block) |
| **R17 — Your binary is also the subprocess** | A multi-process engine (CEF) relaunches the **same executable** with `--type=...`: `CefExecuteProcess` must run at the start of `main`, before log/window/GL; it returns -1 when the process is not a subprocess and the engine carries on. If it is not cut off there, the subprocess starts the engine's full initialization in parallel to the main process | `WebUIRuntime::ejecutarSubproceso` in `main.cpp` and `main_juego.cpp` (see §13.4) |
| **R18 — Generate per configuration whatever depends on the configuration** | A multi-config generator (Visual Studio, Ninja Multi-Config) evaluates generated content once per configuration: whatever depends on the configuration (a binary's path, `$<TARGET_FILE:...>`) cannot live in a single shared file, or CMake aborts with `Evaluation file to be written multiple times with different content`. The file goes to `.../$<CONFIG>/...` and the consumer's include to its configuration's folder | `FunshiEngineGL/CMakeLists.txt` (generated header for the test plugins; see §14.4) |
| **R19 — Declare each type with the same class-key in the definition and in the forward declaration** | MSVC puts the class-key (`class`/`struct`) in the symbol name: if one header forward-declares the type with one key and another defines it with the other, the definition and the reference get different names and linking fails with LNK2019 even though the code is identical (GCC and Clang ignore it). The forward declaration copies the definition's key, and the warning that anticipates it (C4099 in MSVC, `-Wmismatched-tags` in GCC and Clang) becomes an error | `FunshiEngineGL/src/Rendering/MeshRenderer.h`, `FunshiEngineGL/src/Rendering/DibujoModelo.h` (see §15.4) |
| **R21 — Identify by the library's own type, not by RTTI** | A library compiled without type information (`/GR-` in MSVC) emits its virtual method tables without a typeinfo pointer: `dynamic_cast` reads that pointer and the process aborts with an *access violation* inside `__RTDynamicCast`. vcpkg's Bullet package is built that way on purpose (the `rtti` feature is inverted). To recognize a class, use the library's own API (in Bullet, the "shape type" returned by `getShapeType()`) and a `static_cast` after the check | `FunshiEngineGL/src/Objetos/Componentes/Colliders/TiposShapeBullet.h` (see §17.4) |
| **R22 — Bound every length read from disk** | A block's length is controlled by the file: using it as is as an allocation size throws `std::length_error` or exhausts memory, and both end in `std::terminate`. Every length is bounded with a maximum per type **and** checked against the content left in the stream; invalid data stops the read with an error, it never aborts | `FunshiEngineGL/src/Herramientas/LimitesSerializacion.h` (see §18.4) |
| **R23 — The tag rules over the saved data** | A `std::variant` only allows one active alternative: if the field's type changed since it was saved, the saved value can no longer be reinterpreted and reading it throws `std::bad_variant_access`. When matching by name, if the tag does not match the field's, the field's default value is used | `FunshiEngineGL/src/Behaviour/Reflection/BehaviourReflection.cpp` (see §19.4) |
| **R24 — The iterator advance goes in the increment clause** | In a loop over a linked list, with the advance at the end of the body, a `continue` skips it and the loop spins on the same element forever. With the advance in the `for`'s increment clause, no statement in the body can skip it | `FunshiEngineGL/src/Rendering/SceneRenderer.cpp` (see §20.4) |
| **R25 — The availability query is the result of the loading** | If loading function pointers checks thirty functions and the availability query looks at only one, there is a state in which loading failed and the query says everything is fine: the engine calls a null pointer. The query returns the result of the loading | `FunshiEngineGL/src/Rendering/Backend/GLFuncs.h` (see §21.4) |
| **R26 — The frame starts clean** | Drawing onto the framebuffer without clearing color and depth assumes the driver left the depth buffer at 1.0: not all of them do. The depth test then discards everything that is drawn and the window stays black, with no error or warning. Every frame clears color and depth with the appearance profile's color, and the editor and the exported game use the same helper | `FunshiEngineGL/src/Rendering/FondoEscena.h` (see §22.4) |
| **R27 — Whatever only another tool compiles, compile it in the engine too** | A translation unit the engine's build excludes because another tool compiles it (the exporter generates its own project) stays uncompiled in the suite and the CI: its errors only show up when the user exports, and only on the platform that exports. The engine compiles it in a target of its own, and the generated tool declares the flags it needs instead of inheriting those of the working build | `FunshiEngineGL/CMakeLists.txt` (`runtime-compile-check` target) and `FunshiEngineGL/src/Exportador/GameExporter.cpp` (see §23.4) |
| **R28 — An operation's result is kept and shown** | If the interface decides what to draw with the "in progress" flag, the final message (success or error) is drawn only while the operation runs: when it ends, the flag turns off, the form reappears and the user sees neither the failure nor the confirmation. The operation's state has explicit phases (configuration → in progress → result) and the interface draws what the phase says; the reason for an earlier rejection stays in the state, and the data the operation needs arrives through **every** path that can open it | `FunshiEngineGL/src/Exportador/EstadoExportacion.h` (see §24.4) |
| **R29 — Dependency closure is transitive** | If the executable imports a library and that library imports another, both have to be next to the executable: packaging only the direct dependencies leaves the process asking the system for libraries that are not there | `FunshiEngineGL/src/Exportador/ImportacionesPE.h` (see §25.4) |
| **R30 — Each compiling operation, with its own directory** | A working directory with a fixed name gets emptied by the second compiling operation while the first is still running, and the first fails with errors that are not from its own code. The directory is reserved atomically and is single-use | `FunshiEngineGL/src/Exportador/GameExporter.cpp` (see §26.4) |
| **R31 — One reader per platform behind a contract** | The system's file clipboard is not text: Windows publishes a binary `CF_HDROP` block and Linux a `text/uri-list`. The domain asks a contract for the paths and each platform translates its format, with the translation in pure functions that are tested without a clipboard | `FunshiEngineGL/src/FileManager/PortapapelesParsers.h` (see §27.4) |
| **R32 — The system queues, the view drains** | The window library delivers file drops in its event loop, outside the frame: at that point the view does not yet know which folder it is showing. The service queues the paths and the view drains them in its frame, which is when it knows the destination | `FunshiEngineGL/src/FileManager/ReceptorDropGlfw.h` (see §28.4) |

---

## 5. Guiding Principle

> **"Do not wait for the tool to tell you; invalidate the state you control yourself."**

When your code **writes** to an external resource (FS, GPU, child process, network), **you** are the source of truth about when that resource changed. Invalidate your caches **at the same point where you write**, not in the next frame, not in a callback, not in a timer.

The second concept (§6) follows the same spirit from the other side: **assume
nothing about the external resource**. If the write can fail without warning,
check it; if the path may not be writable, test it before building all the work
on top of it.

---

## 6. Second concept: **Write rejected in the installation directory**

Different from the concept in §1: here the operation does **not** work, and the
reason is that the process has no write permission on the destination path. It
is documented separately because the cause is not latency but Windows's
permission model combined with an installer that runs elevated and an
executable that does not.

### 6.1 Problem description

The engine saved **all** its user data (projects, scenes, configurations,
`imgui.ini`) in `<directorioEjecutable>/FunshiEngine-DATA`. With the Windows
installer that resolves to `C:\Program Files\FunshiEngineGL\FunshiEngine-DATA`,
where the process **cannot write**.

### 6.2 Symptoms

- Opening, navigating and reading in the engine work normally (reads do not
  fail).
- Creating a project, saving the configuration or saving the scene **produce no
  visible error**: the in-memory state changes and on reopening nothing was
  kept.
- The visible symptom arrives later and through another path: when opening a
  script's inspector, the engine died with `std::bad_variant_access`
  (`std::get: wrong index for variant`). The cause was the divergence between
  what the engine **believed it had written** and what was really on disk,
  which threw the `SerializeField` tree out of alignment.
- The development build, in a user folder, **reproduced nothing**, because
  writing is allowed there.

### 6.3 Root cause

Three facts that each seemed harmless and together shut the door:

| # | Fact | Consequence |
|---|-------|--------------|
| 1 | `PrivilegesRequired=admin` in the `.iss` | The installer runs as administrator and installs to `Program Files`. |
| 2 | The `.iss` creates `{app}\FunshiEngine-DATA` **without a `Permissions:` directive** | The folder inherits the ACLs of `Program Files`: `Users` has read and execute, **not** write. |
| 3 | The `.exe` has no `requestedExecutionLevel` manifest | The engine runs as a normal user, not elevated, and therefore without those permissions. |

The aggravating factor: **no caller checked the return value of the writes**
(`crearArchivo`, `guardarGeneral`, `saveScene`, … returned `bool` and it was
ignored). That is why the failure was silent instead of a reported error.

Today the installer is **per user** (`PrivilegesRequired=lowest`, with which
Inno Setup maps `{autopf}` to `%LOCALAPPDATA%\Programs`), so the executable's
folder is in the profile and the problem no longer reproduces in a new
installation. The three facts are still possible through other paths (a copy of
the engine in `Program Files`, a data folder mounted read-only, an elevated
process), so the pattern in the next section stays as a safety net and not as
the normal path. Also, since the engine resolves the root by actually testing
the write, a change in the destination is detected by itself: if `{app}` stops
accepting writes, the data goes to the user's folder without touching anything.

### 6.4 Canonical solution (Pattern R8 — Resolve the path, test the write)

**Do not assume the destination directory is writable: test it, and have a plan
B.** The check has to be a real write, not existence or readability, because in
`Program Files` the folder exists and is readable and nothing can be created
inside it anyway.

```cpp
// NO alcanza: la carpeta existe y es legible, pero escribir falla.
if (fs::exists(dir)) return dir;

// Sí alcanza: se abre y se cierra un archivo; se borra acto seguido.
std::error_code ec;
fs::create_directories(fs::path(dir), ec);
if (ec) return fallback;
const fs::path prueba = fs::path(dir) / ".funshi_prueba_escritura";
{
    std::ofstream salida(prueba, std::ios::binary | std::ios::trunc);
    if (!salida.is_open()) return fallback;
}
fs::remove(prueba, ec);
return dir;
```

Complementary rules:

- **Decide once per process**, not per call: the test touches the disk and the
  answer is the same for the whole life of the process.
- **Cache the decision** with a function-scope `static`.
- **Expose whether plan B kicked in** (`datosEnRutaDeUsuario()`) so it can be
  reported on the console or in the status bar, instead of letting the user
  discover the change of location blindly.
- **Migrate without overwriting**: if there is data in the previous path, copy
  it **only if the destination is empty**, never on top of what is already
  there.
- **Check the return values of writes** when the destination path is not
  reliable. Rule R7 still applies, but it does not cover the "I wrote and
  nothing happened" case.
- **Prefer making the path writable before relying on plan B**: installing per
  user (`PrivilegesRequired=lowest`) makes the destination the user's own and
  removes UAC along the way. The pattern remains mandatory because the
  destination can change without anyone deciding it (a folder mounted
  read-only, a copy to another location, a process running elevated).
- **Be able to test the decision without the executable**: the choice between
  the two candidates was isolated in `ProjectPathsDetalle::elegirRaizDeDatos`,
  without a cache and with the paths as parameters, so tests can exercise it
  with fake paths. "Not writable" is simulated with a path under a regular
  file: it fails the same way on Linux and Windows and does not depend on
  permissions.

### 6.5 Instance log

| # | Location | Operation | Tool/OS | Fix Applied | Commit |
|---|-----------|-----------|----------------|--------------|--------|
| 1 | `ProjectPaths::directorioBase()` | Save project, scene, config and `imgui.ini` | Windows / `Program Files` / installer ACLs | Pattern R8: write test + fallback to `%APPDATA%` / `$XDG_DATA_HOME`, cached decision, migration without overwriting | `fix(configuracion): resolver la raiz de datos cuando no se puede escribir` |
| 2 | `SettingsScript.cpp` (reading `SerializeField`) | Edit an inspector field | `std::variant` (effect, not cause) | Index bounded to the smaller of the two cardinalities | Same |
| 3 | `Script::cargarSiNecesario()` | Load a script's saved values | `std::variant` (effect, not cause) | `ReflejoScripts::alinearValores()` matches by name when compiling | Same |
| 4 | `redirigirSalidaALog()` in `main.cpp` | Write the startup log | Windows / `Program Files` / installer ACLs | Pattern R8 applied to the log: an ordered list of candidates (`RutasLog::candidatas()`) —data root, executable folder and the system's temp folder— and the **first one that accepts writes** is used; with only the executable folder there was no log and all output went to the console | `fix(ventana): escribir el log de arranque en una carpeta escribible` |
| 5 | Windows installer (`.iss`) | Install without UAC | UAC / ACLs of `Program Files` | `PrivilegesRequired=lowest`: per-user installation, with `{autopf}` mapped to `%LOCALAPPDATA%\Programs`. Verified with the real executable in a read-only folder: it does not write there and everything falls back to the user's data folder. The root choice was isolated in `ProjectPathsDetalle::elegirRaizDeDatos` so it can be tested | `fix(paquete): instalar por usuario sin pedir privilegios de administrador` |

> **Note**: instances #2 and #3 are not the cause of the crash but the place
> where it shows up. The cause is instance #1: without it there would be no
> divergence between the saved value tree and the fields the script exposes.
> All three were fixed because out-of-range access is a real defect in itself:
> the saved scene and the current reflection can always disagree, not only when
> writing fails.
>
> Instance #4 also has a twist that is not about permissions: when writing the
> log in the data root, the `logs/` folder turned out to be one more folder in
> the root and `migrarProyectosAntiguos()` dragged it into `Proyects/`. It is
> documented separately in §11 (Pattern R13).

---

## 7. Third concept: **Misleading offsets in text streams (`tellg`/`seekg` with CRLF)**

Different from §1 (`mtime` latency) and §6 (write permissions): here reading
**does work**, byte by byte, until the code goes back in the file to re-read a
line and the stream does not return to the same place. The cause is that in
text mode the Windows CRT translates `CRLF`↔`LF`, and with that translation
`tellg()` stops returning a physical offset consistent with what `seekg()`
later interprets.

### 7.1 Problem description

`SceneSerializer::load()` opened `SceneBBDDObjetos.txt` in **text mode**. The
`look-ahead` of `loadPreOrder` does the following with each line:

```cpp
const std::streampos markerPosition = file.tellg();  // ¿posición exacta?
std::getline(file, marker);
if (marker no es "=>" ni "<=")
    file.seekg(markerPosition);                      // volver a leerla como línea
```

In text mode, that `seekg(tellg())` **is not idempotent** in MinGW/libstdc++ on
Windows: the re-read starts at a wrong offset.

### 7.2 Symptoms

- The line of the **next sibling** in the children block is re-read
  **truncated** on the left (`"ObjectN2.db"` → `"ectN2.db"`, `"basura"` →
  `"sura"`). Measured with probes: the drift goes from **+2 to +6 bytes** and
  depends on the buffer; it is neither constant nor predictably cumulative.
- **Only with ≥2 siblings at the same level**: with one child per level the
  look-ahead always sees `"=>"` or `"<="` and the `seekg` never runs (which is
  why round trips with a staircase hierarchy did not reproduce it).
- Effect on H-17 (the bug of the "Scene" ghost objects, see
  `PLAN GENERAL DE FIX.md` §20): with the previous code, the truncated line did
  not contain `"ObjectN"` → the id stayed at its default `0` → `loadEntity`
  read `ObjectN0.db` (the **root's** binary) → a `Modelos3D` child named
  "Scene" was born, which, when saved with its own id, **propagated itself**. No
  error in the log: the code did not even warn.
- The index on disk **looks clean** (saving writes sequentially, without
  `seekg`), so inspecting the file reveals nothing.

### 7.3 Root cause

The CRT's `CRLF`↔`LF` translation in text mode makes the position `tellg()`
returns and the one `seekg()` interprets measure different things. The only
guarantee of an exact round trip is **binary** mode, where offsets are literal
bytes. (The engine's other `tellg`/`seekg` uses —`Script`, `Model`, `Material`,
`Transform`, `Modelos3D`— read through `Binario`, which already opens with
`std::ios::binary`: the problem was exclusive to the scene index.)

### 7.4 Canonical solution (Pattern R9 — structured text with seeking in binary mode)

**If the reader goes back (`seekg(tellg())`, peek, re-read), open in binary and
normalize the lines when reading them:**

```cpp
// load(): apertura en binario — offsets de bytes exactos.
std::ifstream file(pathTxt, std::ios::binary);

// helper: getline + recorte del '\r' que en binario ya no traduce nadie.
bool getlineLimpio(std::ifstream& file, std::string& line) {
    if (!std::getline(file, line)) return false;
    if (!line.empty() && line.back() == '\r') line.pop_back();
    return true;
}
```

Complementary rules:

- The `\r` trim has to be in **every** read of that file (main loop,
  look-ahead, block skips): a single non-normalized read breaks
  `line == "<="`.
- **Test with ≥2 consecutive siblings**: it is the only case that exercises the
  re-read `seekg`; a staircase round trip (1 child per level) does not touch
  it.
- Also validate the pattern of each line (`ObjectN<integer>.db`) and skip it
  with a warning if it does not match: it is the safety net for indexes that
  were **already** corrupted with the old format.

### 7.5 Instance log

| # | Location | Operation | Tool/OS | Fix Applied | Commit |
|---|-----------|-----------|----------------|--------------|--------|
| 1 | `SceneSerializer::load()` / `loadPreOrder` (look-ahead, line ≈518/563) | Load the project's scene | MinGW/libstdc++ on Windows, CRT in text mode with CRLF | R9: open in binary + `getlineLimpio()`; strict line validation with a warning | `fix(escena): impedir los objetos fantasma Scene y leer el indice en binario` |

---

## 8. Fourth concept: **UTF-16 environment blocks rejected for lack of `CREATE_UNICODE_ENVIRONMENT`**

Different from §1 (stale cache), §6 (write permissions) and §7 (text offsets):
here the call **fails on the spot**, with a generic error code, and what is
misleading is that *every* block looks invalid —even the one the system itself
gave you. Suspicion goes towards the block's content ("my parser corrupts the
UTF-16") when the problem is a flag that was not passed.

### 8.1 Problem description

`CreateProcessW(..., lpEnvironment, ...)` interprets `lpEnvironment` as **ANSI
unless `CREATE_UNICODE_ENVIRONMENT` (0x400) is passed** in `dwCreationFlags`.
The contract is documented in MSDN, but it is invisible in the function's
signature: there is no encoding parameter, only the flag. Without it, a
perfectly formed UTF-16 block is read byte by byte:

```text
bloque UTF-16:   'P' 00 'A' 00 'T' 00 'H' 00 ...
leído como ANSI: "P"      ← termina en el primer NUL
```

leaving a "key" without `=` (or simply an empty string), and the system
answers `ERROR_INVALID_PARAMETER` (87).

### 8.2 Symptoms

- `CreateProcessW` returns **87** with **any** block that contains variables,
  including a **literal copy** of the parent process's own block and the
  **official** block from `CreateEnvironmentBlock` (userenv): the content does
  not matter, so "checking the parser" is a dead end.
- An **empty** block (two NULs) **does** work —it looks like an intermittent
  failure or one that depends on some specific variable.
- The same block passed through `CreateProcessA` (ANSI is its default) **does**
  work, and so does .NET (`ProcessStartInfo.Environment`, which does add the
  flag): only the *W + UTF-16 + no flag* combination fails.
- Since `lpEnvironment=NULL` (inherit the environment) never fails, the bug
  stays latent until a single piece of code that passes a block shows up (extra
  environment, vcvars harvest).

### 8.3 Root cause

The flag is missing from the call. Diagnosis by reduction (probe
`FunshiEngineGL/sondas/sonda_bloque.cpp`): empty block ✓ / `A` with block ✓ /
without block ✓ / `.NET` ✓ / literal copy ✗ / userenv ✗ / any map ✗ → the only
difference was `dwCreationFlags=0`.

### 8.4 Canonical solution (Pattern R10 — the encoding flag travels with the data)

```cpp
const DWORD flags = bloque ? CREATE_UNICODE_ENVIRONMENT : 0;
CreateProcessW(nullptr, linea, nullptr, nullptr, heredar, flags,
               bloque, cwd, &si, &pi);
```

Complementary rules:

- The flag is decided **inside** the function that receives the block: an API
  that accepts blocks cannot delegate the encoding to the caller —if the caller
  can get it wrong, that error cannot be tested in the calling layer.
- `CreateProcessA` with an ANSI block needs no flag; when porting from `A` to
  `W` you have to remember to add it (the compiler does not warn).
- **Test with a child that receives and reports the variable** (not just
  `rc==0`): a block that was accepted but ignored would give `rc=0` with the
  inherited environment and would go unnoticed.

### 8.5 Instance log

| # | Location | Operation | Tool/OS | Fix Applied | Commit |
|---|-----------|-----------|----------------|--------------|--------|
| 1 | `Proceso::lanzar()` (`src/FileManager/Proceso.cpp`) | Spawn with its own environment (extra variable and vcvars block) | Win32 `CreateProcessW` | R10: `CREATE_UNICODE_ENVIRONMENT` conditional on there being a block | `fix(scripts): invocar el compilador y los sondajes sin cmd.exe` |

---

## 9. Fifth concept: **A loaded image locks its file (Windows)**

Different from §1 (cache with a stale `mtime`), §6 (folder permissions) and §8
(environment encoding): here the file is writable, the process has permission
and the operation succeeds the other times. What changes is that **another part
of the process already has the image loaded**, and the system holds the file
while that load lives. The error —permission denied— points exactly at what is
not missing, and an afternoon is lost testing permissions, antivirus and
deleting temporary files.

### 9.1 Problem description

`dlopen`/`LoadLibrary` maps the `.dll` into the process and the system leaves
the file write-locked while the image stays loaded (on POSIX there is no lock:
rewriting a mapped file is allowed). If the process invokes the linker again
with **the same output path** —recompiling the same artifact—, `ld` cannot open
its output file and aborts:

```text
ld.exe: cannot open output file C:\...\script_<hash>.dll: Permission denied
collect2.exe: error: ld returned 1 exit status
```

The artifact key is computed from source path + compiler + flags, so all the
components that point to the same source share the same output: recompiling for
the second component is, inevitably, trying to rewrite what the first one
already loaded. `FreeLibrary`/`dlclose` is the only thing that releases the
file.

### 9.2 Symptoms

- The failure **is not a compile error but a link error**, and it shows up
  where `ld` opens its output: the code translated from the source is fine.
- It only happens when **two components share the same source** and the first
  one already loaded the artifact; with a single component per source it does
  not reproduce.
- The same file, with the same permissions, is written without problems
  seconds before and seconds after (outside the window in which the image is
  loaded): it looks like a permissions or antivirus problem and it is not.
- It does not show up on POSIX, which suggests a filesystem problem when it is
  an operating system one.

### 9.3 Root cause

1. Recompilation was decided by the `mtime` **stored in the component**
   (`salida.mtimeFuente`), empty in a component freshly loaded from the scene:
   it always recompiles, even if the artifact was written milliseconds ago.
2. The compile queue enqueues **per component**, without grouping by source,
   so both arrive in the same pass and in series.
3. The first one links, does `dlopen` and leaves the file locked; the second
   one links again onto that same path: denied.

### 9.4 Canonical solution (Pattern R11 — decide by the artifact's freshness, not by the state of whoever asks to compile)

- Recompilation is conditioned on **the artifact being missing or older than
  its source** (`last_write_time(artifact) < last_write_time(source)`). It is a
  property of the **file**, not of the component that asks for the load: an
  up-to-date artifact is used as is and the second component just opens it
  again (the library is referenced, not duplicated), without going through the
  linker.
- The artifact key still carries the compilation contract (compiler + flags):
  changing the flags changes the key, the "new" output does not exist and it
  recompiles by itself, without deleting temporary files by hand.
- When it does have to recompile (the source was edited), whoever has it loaded
  unloads it **before** compiling again (`Script::recargar` →
  `ScriptRuntime::descargar` → `FreeLibrary`): that way the file is free for
  the linker.

Mitigation checklist:

- [ ] Do not invoke the linker on an artifact that **this process** has loaded:
      check it by file freshness before compiling.
- [ ] If it has to be rewritten, unload **first** every instance that loads it
      and only then compile and load again.
- [ ] Look at both fronts: who asks for the compilation and who has the file
      open in this process.
- [ ] Test: two components on the same source, the second with an empty load
      structure, and check that it loads **without** rewriting the artifact.

### 9.5 Instance log

| # | Location | Operation | Tool/OS | Fix Applied | Commit |
|---|-----------|-----------|----------------|--------------|--------|
| 1 | `BackendCpp::compilarYCargar()` (`src/Behaviour/Backends/BackendCpp.cpp`) | Compile the script when entering Play with two objects on the same `.cpp` | MinGW `ld` on Windows (`LoadLibrary`) | R11: `artefactoVigente()` (exists and is not older than the source) decides recompilation; same criterion in `BackendJava` for the `.class` | `fix(scripts): no recompilar un artefacto que ya esta al dia` |

---

## 10. Sixth concept: **A Core Profile context rejects every draw without a bound VAO**

### 10.1 Problem description

In an OpenGL **core** profile, *Vertex Array Object* 0 is not a usable object:
the API removed it to force the modern pipeline. Any draw call
(`glDrawArrays`, `glDrawElements`, instanced or not) with **no VAO bound** is
rejected with `GL_INVALID_OPERATION` and **draws nothing**. Since the error
neither interrupts nor prints anything by default (Mesa does not log
`glGetError`), the symptom looks like "the pass does nothing" and not like a
compile or shader error.

The typical case that falls into this is the **attribute-less** pass: a shader
that builds its vertices with `gl_VertexID` (fullscreen triangle,
post-processing, stencil) and therefore has no VBO. It is easy to believe that
"there is no geometry, so no VAO is needed": with that reasoning the pass works
in a compatibility context and not in the core one the engine asks for.

### 10.2 Symptoms

- A whole pass (background, sky, post-processing) **never shows up**, while the
  rest of the scene draws fine.
- The affected area shows the framebuffer's **clear color** (or whatever was
  left by a previous pass), not black or garbage.
- No messages: no shader compile error, no exception, no log line. The shader
  links, the uniforms are found and uploaded successfully.
- The values the pass should use arrive correctly (they can be traced through
  the log up to `setUniform`): the problem is not in the data.
- Reproducible on drivers that enforce strict core (Mesa with
  `GLFW_OPENGL_CORE_PROFILE`, macOS, modern GPUs); in a compatibility context
  the same code may work and hide the bug.

### 10.3 Root cause

```cpp
// Pasada sin atributos (fallaba): el shader usa gl_VertexID, asi que "no
// necesita VAO"... en un contexto de compatibilidad.
backend.useProgram(skyProgram_);
backend.setUniformVec3(locTop, colorSup);
glDrawArrays(GL_TRIANGLES, 0, 3);   // <-- sin VAO ligado: GL_INVALID_OPERATION
```

The engine unbinds the VAO at the end of each draw (`glBindVertexArray(0)`) and
ImGui's backend restores the previous VAO when closing its frame, which is 0.
That is why the state when entering the pass was "no VAO": in core, the draw is
discarded.

Direct check (`glGetError` after the draw): `0x0502` = `GL_INVALID_OPERATION`
and the pixels stay at the clear color; binding an empty VAO, the same draw
returns `GL_NO_ERROR` and paints the expected gradient.

### 10.4 Canonical solution (Pattern R12 — whoever draws owns their VAO)

**Every attribute-less pass needs a bound VAO, even an empty one**, and that VAO
must be owned by whoever performs the draw, not by the caller:

```cpp
void OpenGL3Backend::drawFullscreenTriangle() {
    if (vaoPantallaCompleta_ == 0) GLFuncs::pfnGenVertexArrays(1, &vaoPantallaCompleta_);
    GLFuncs::pfnBindVertexArray(vaoPantallaCompleta_);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    GLFuncs::pfnBindVertexArray(0);
}
```

Key points:

- The empty VAO is created **only once** and reused; no geometry or attributes
  need to be uploaded.
- The draw goes through the **backend** (`IRenderBackend`), not through a loose
  `glDrawArrays` in the scene layer: that way the graphics state stays in the
  only layer that owns it, and any future pass reuses the same path.
- Outside the backend, the general rule is: **if there is a `glDraw*`, there is
  a `glBindVertexArray` before it** (meshes and line batches already did this).

Mitigation checklist:

- [ ] Review every `glDrawArrays`/`glDrawElements` in the engine and confirm it
      has a bound VAO (its own, the backend's or that of the object that draws).
- [ ] In a new attribute-less pass, use the backend's fullscreen pass instead of
      calling `glDrawArrays` directly.
- [ ] When debugging "a pass paints nothing": `glGetError` right after the draw
      (`0x0502` = missing VAO) and read framebuffer pixels to tell "does not
      draw" apart from "draws with another color".
- [ ] Do not trust "there is no geometry, no VAO needed": in core the VAO is
      always mandatory.
- [ ] Test: a probe that runs the same pass with and without a bound VAO and
      compares pixels (the probe lives outside the repo; the fix is closed with
      the validation in the app).

### 10.5 Instance log

| # | Location | Operation | Tool/OS | Fix Applied | Commit |
|---|-----------|-----------|----------------|--------------|--------|
| 1 | `SceneRenderer::dibujarCielo()` (`src/Rendering/SceneRenderer.cpp`) | Gradient sky (fullscreen triangle with `gl_VertexID`) without a bound VAO in a core context | OpenGL core (`GLFW_OPENGL_CORE_PROFILE`, Mesa 4.6) | R12: `IRenderBackend::drawFullscreenTriangle()` owns an empty VAO and binds it internally | `fix(rendering): ligar VAO en el pase a pantalla completa del cielo` |

---


## 11. Seventh concept: **A compatibility migration takes away the engine's folders**

Different from §6: here the write **does work**. The damage is done a few
seconds later by the engine's own code that reorganizes the data folder.

### 11.1 Problem description

The data root (`FunshiEngine-DATA/`) holds two things at once: the user's
projects and the engine's folders (`Proyects`, `Configuraciones`,
`Exportaciones`, `logs`). To migrate projects from an old structure,
`migrarProyectosAntiguos()` walks **everything** in the root and moves into
`Proyects/` every folder whose name is valid as a project:

```cpp
for (const auto& entry : std::filesystem::directory_iterator(base, ec)) {
    if (!entry.is_directory(ec)) continue;
    const std::string nombre = entry.path().filename().string();
    if (ProjectPaths::esNombreValido(nombre) && !existeDir(proyectsDir + "/" + nombre)) {
        std::filesystem::rename(entry.path(), proyectsDir + "/" + nombre, ec);
    }
}
```

`esNombreValido()` is the **only** barrier: an engine folder whose name is not
in the reserved list behaves like a legacy project.

### 11.2 Symptoms

- The folder is created and the file is written into it **correctly**.
- In the same startup, the folder disappears from its place and shows up nested
  inside `Proyects/`, with its contents inside.
- The engine announces a path that is no longer the real one: the log says
  `Log en: <raiz>/logs/…` and the file is in `<raiz>/Proyects/logs/…`.
- On the next startup a new, empty folder is created, so the symptom renews
  itself and looks intermittent.
- There is no error at all: `rename()` within the same volume works.

### 11.3 Root cause

The list of reserved names and the migration were written at different times,
and the list was not revisited when a new folder was added to the root. The
defect is not in the migration (which does what it should for what it knows),
but in the fact that **the knowledge of "this is mine" has no single source**:
it lives in a list of strings that people forget to update.

### 11.4 Canonical solution (Pattern R13 — declare the reservation when creating the folder)

**Every folder the engine creates inside the data root is declared reserved in
the same change that creates it.** If the name is reserved, the migration
ignores it and the user cannot pick it as a project name either, which is
exactly what has to happen.

```cpp
// La lista es la frontera entre "carpeta del motor" y "proyecto del usuario".
// Si añades una carpeta aquí abajo, añádela también a esReservado().
static const char* reservados[] = {
    "Proyects", "Configuraciones", "Exportaciones",
    "Binarios", "Memory", "Interfaces", "Sonidos",
    "Configuracion.json", "imgui.ini", "logs"
};
```

Operating rule: **the proof that an engine folder is not moved is that its name
is not valid as a project.** There is no need for a parallel list where the
folder is created.

Checklist before closing a change that creates a folder in the data root:

- [ ] The name is in `esReservado()` (or matches the `src*` pattern).
- [ ] There is a test that pins `!esNombreValido(<name>)` for that name.
- [ ] A full engine startup leaves the folder where it was created: it is
      checked on disk **after** initialization, not right after creating it.
- [ ] If the folder can live alongside projects, the on-screen name and the
      documentation mention it in the root's tree.

### 11.5 Instance log

| # | Location | Operation | Tool/OS | Fix Applied | Commit |
|---|-----------|-----------|----------------|--------------|--------|
| 1 | `ProjectPaths::esReservado()` | Create `logs/` in the data root when writing the startup log | `std::filesystem` / any OS | Pattern R13: `logs` becomes a reserved name, so `migrarProyectosAntiguos()` does not move it to `Proyects/` and no project can use that name | `fix(ventana): escribir el log de arranque en una carpeta escribible` |

---

## 12. Eighth concept: **A value baked in at build time works on its machine and nowhere else**

Different from §6: here the path is correct on the machine that built it and
does not exist on the user's. There are no permissions or latency involved; the
value travels with the binary and points to a place that only exists on the
origin machine.

### 12.1 Problem description

CMake bakes values from its own machine into the binary: the compiler path
(`FUNSHI_CXX_COMPILER = ${CMAKE_CXX_COMPILER}`), the headers folder
(`FUNSHI_SRC_DIR`), the CRT runtime flag. The development build has all of
them at hand, so it is never noticed in the editor.

When publishing, the distributed `.exe`/`setup.exe` carries paths like

    C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Tools\MSVC\…\cl.exe

that do not exist on the user's machine. The engine invoked that path as is.

### 12.2 Symptoms

- The C++ script does not compile in the installed package. The error is "file
  not found" with a Visual Studio path the user never wrote: it says nothing
  about why or what to do.
- With Visual Studio installed and working on the machine, the failure
  persists: the baked path does not exist, so its `vcvars64.bat` was not
  derived either, and the compiler would also have needed that environment.
- With MinGW/g++ installed, it does not work either: the baked path (MSVC's)
  takes precedence over what the PATH can actually resolve.
- In the development build everything works, because the paths do exist
  there.

### 12.3 Root cause

The baked value was consumed without checking anything. It was taken for
granted that the machine running the binary is the one that built it, and none
of the three pieces had a plan B: the path was invoked without asking whether it
exists, the headers folder likewise, and the vcvars environment was derived by
walking up from a foreign path (which is why it never showed up).

### 12.4 Canonical solution (Pattern R14 — Resolve at runtime, with the baked value as a last resort)

**A baked value is a hint, not a truth.** When consuming it:

1. **Environment override first**, and it always wins: it is an explicit
   request.
2. **Check that the baked value exists** before using it. If it does not, it is
   not invoked: move on to the next step.
3. **Look for the tool on the machine**, as is already done with the JDK
   (`ResolucionJdk`) and the headers (`RutaCabecerasScript`).
4. **Degrade to a name without a path** (`cl`, `g++`, `javac`): the PATH
   resolves it, which is the only thing that can be asserted without knowing the
   machine. With the vcvars environment in the PATH, plain `cl` works and also
   avoids tying the engine to an installed version.
5. **Warn when an environment override does not exist**, instead of failing
   silently further down with a message that does not point at the cause.

And so the decision can be verified where there is no Windows, leave it in
**pure functions with the data as parameters** (`elegirCompilador`,
`vcvars64EnRaices`, `RutaCabecerasScript::resolver`, `ResolucionJdk`), which the
test exercises with fake paths. "Does not exist" is simulated with a path
**under a regular file**: it fails the same way on Linux and Windows and does
not depend on permissions.

### 12.5 Checklist

- [ ] Does the value CMake bakes in exist on the user's machine? If not, is
      there a plan B and is it written down?
- [ ] Is there an environment override, and does it win over the baked value?
- [ ] Is the final degradation a name the PATH resolves?
- [ ] Is the decision isolated in a testable function, with the "does not
      exist" case simulated without depending on the OS or permissions?
- [ ] Does the error the user sees say which path was used and why?
- [ ] Is there a place where the baked path appears **without** being checked?
      `grep FUNSHI_ CMakeLists.txt` to list them.
- [ ] If the baked value is the path of a **file** and the resolver expects a
      **folder**, is it recognized for what it is? Passing it where roots are
      expected discards it silently, also on the machine where it was built.
- [ ] What **kind** of thing does the CMake variable bake in (file or folder),
      and does whoever consumes it know?

### 12.6 Instance log

| # | Location | Operation | Tool/OS | Fix Applied | Commit |
|---|-----------|-----------|----------------|--------------|--------|
| 1 | `BackendCpp::compilador()` | Compile a C++ script in the installed package | CMake `CMAKE_CXX_COMPILER` / Visual Studio | Pattern R14: `FUNSHI_CXX` rules; the baked value only if it exists; otherwise `cl` from the PATH with the machine's toolset, or `g++`; a warning if the override does not exist | `fix(scripts): resolver el compilador en la maquina y no solo en el build` |
| 2 | `vcvars64Ruta()` | Derive the script's MSVC environment | Visual Studio | Pattern R14: `vcvars64EnRaices` looks for `vcvars64.bat` two levels deep in the VS roots (covers the Build Tools), with the roots as a parameter | Same |
| 3 | `RutaCabecerasScript::resolver` | Find `include` in the installed package | Baked relative `include` | Earlier instance of the same pattern (baked value as a hint, resolved at runtime) | `fix(scripts): resolver las cabeceras del script en la maquina del usuario` |
| 4 | `ResolucionJdk::conBibliotecaHorneada` | Find the JVM when no system root has `libjvm` | Baked `JAVA_JVM_LIBRARY` | The baked value is the path of the **file**, not a root: in the list of roots it was always discarded. It is resolved separately, and only if the file exists on this machine | `fix(scripts): usar la biblioteca horneada cuando existe en la maquina` |

---

## 13. Ninth concept: **The multi-process web engine relaunches your binary**

### 13.1 Pattern

CEF is multi-process by design: the main process launches the **same
executable** (or `cef_subprocess.exe` on Windows if it exists) with
`--type=renderer|gpu-process|utility|zygote` for each role. The entry point
must run `CefExecuteProcess` **first thing in `main`** and cut the process off if
that role is not the engine's: only the main process goes on with the window,
log, GL and CEF initialization (`CefInitialize`).

### 13.2 Symptoms

- The "main" process starts more than one window, or a single one with a
  duplicated log: the subprocess ran the engine's full initialization.
- `ps` shows `--type=...` processes that outlive the window or die with an
  error on close (shutdown run twice or in the wrong process).
- Without `CefInitialize` with `external_message_pump`, CEF's callbacks are not
  pumped and the views stay unpainted even though `CefInitialize` returned true.

### 13.3 Cause

CEF's contract requires the role branching to happen **before** any engine
initialization (see the CEF documentation: `CefExecuteProcess` "should be called
first in main"). It returns the role's exit code if the process is a
subprocess, or -1 if it should carry on. Placing the call after opening the
window/log/GL makes the subprocess role start the whole engine at the same time
as the main process.

### 13.4 Canonical fix

```cpp
// Al comienzo de main, antes de registrar señales/log/ventana/GL:
const int codigo = WebUIRuntime::ejecutarSubproceso(argc, argv);
if (codigo >= 0) return codigo;   // rol de subproceso: no se arranca el motor
// -1: proceso principal, sigue el arranque normal.
```

`WebUIRuntime::ejecutarSubproceso` delegates to the active backend
(`IWebUIBackend::ejecutarSubproceso`; the null one returns -1). Initialization
goes **after** creating the GL context (`WebUIRuntime::inicializar`), pumping
once per frame (`WebUIRuntime::bombear`, `CefDoMessageLoopWork` with
`external_message_pump`) and shutdown (`WebUIRuntime::apagar` →
`CefShutdown`) after unloading every view and before tearing down ImGui/GL. The
same four points go in `main.cpp` (editor) and `main_juego.cpp` (exported game),
under `FUNSHI_CEF`.

### 13.5 Mitigation checklist

- [ ] `ejecutarSubproceso` is the **first** call of the entry point, with no log
      or window before it.
- [ ] The process that is not a subprocess gets -1 and startup continues as
      usual (without CEF compiled in, the null backend always returns -1).
- [ ] `inicializar` is called once, with the GL context created; if it fails,
      the runtime falls back to the null backend and the engine carries on (it
      never aborts).
- [ ] `bombear` every frame on the main thread; `apagar` after unloading the
      views and before destroying ImGui/GL.
- [ ] The exported game repeats the same four points: with CEF compiled in, its
      binary is **also** the subprocess.
- [ ] CEF's runtime (`.so`/`.dll` + `resources.pak` + `icudtl.dat` +
      `locales/`) sits next to the executable; if it is missing, `inicializar`
      returns false and the GUI shows the reason in the view, without breaking
      startup.

### 13.6 Instance Log

| # | Location | Operation | Tool | Fix Applied | Commit |
|---|-----------|-----------|-------------|--------------|--------|
| 1 | `main.cpp::EjecutarMotor`, `main_juego.cpp::EjecutarJuego` | Startup of the editor and of the exported game with the CEF backend | Multi-process CEF 154 | The four points of §13.4 under `FUNSHI_CEF`, with a fallback to the null backend | `feat(webui): backend CEF off-screen, recarga en caliente y preview de interfaz` |

Evidence from the earlier probe (`FunshiEngineGL/sondas/cef_probe/`, local):
with `CefExecuteProcess` at the start of `main`, the roles `--type=gpu-process`,
`--type=renderer`, `--type=utility` and `--type=zygote` were relaunched on the
same binary and the main app carried on; `OnPaint` painted the DOM with external
CSS/JS and the bitmap was uploaded to a texture byte by byte.

---

## 14. Tenth concept: **A file generated at configure time is valid for one configuration and no other**

### 14.1 Pattern

A **multi-config** generator (Visual Studio, Ninja Multi-Config) builds each
configuration in its own folder (`build/Debug/`, `build/Release/`) and evaluates
generated content **once per configuration**. Whatever depends on the
configuration —the path of a binary, of a library— cannot be written to a
single shared file: each evaluation would produce different content at the
same destination.

CMake puts it like this: `file(GENERATE)` aborts with

```
CMake Error in CMakeLists.txt:
  Evaluation file to be written multiple times with different content.
```

when the content varies between configurations and the output is the same.

### 14.2 Symptoms

- **Configuration** fails with `Evaluation file to be written multiple times
  with different content`, and the error names the generated file (for example
  `generated/RutasPluginsMods.h`). The failure is in the generation phase:
  nothing is compiled.
- The same code **works** with Ninja or Makefiles (a single configuration) and
  **fails** with Visual Studio. A green CI says nothing about the Visual Studio
  build, which is the one that produces the Windows installer.
- With `Ninja Multi-Config` the failure reproduces on any operating system: it
  is not a Windows problem.

### 14.3 Cause

`file(GENERATE)` is evaluated once per configuration. If the content uses
something that changes with the configuration —`$<TARGET_FILE:tgt>`, which
points to `build/<CONFIG>/tgt`— and the output file is the same for all of
them, each configuration wants to write different content to the same place.

### 14.4 Canonical fix (Pattern R18 — generate per configuration whatever depends on the configuration)

1. The generated **file** carries the configuration in its path, so CMake writes
   one per configuration and stops complaining:

   ```cmake
   file(GENERATE OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/generated/$<CONFIG>/RutasPluginsMods.h
       CONTENT "... $<TARGET_FILE:mods-test-plugin-a> ...")
   ```

2. The consumer's **include** points to its configuration's folder:

   ```cmake
   target_include_directories(mods-tests PRIVATE
       ${CMAKE_CURRENT_BINARY_DIR}/generated/$<CONFIG>)
   ```

   With a single-configuration generator, `$<CONFIG>` is the build type
   (`Release`), so the include keeps resolving the same as before.

Alternatives when the consumer can receive the path by other means:
`target_compile_definitions` with `$<TARGET_FILE:...>` (the value is also
evaluated per configuration) or locating the artifact at runtime from the path
of the executable itself.

### 14.5 Mitigation checklist

- [ ] No `file(GENERATE)` writes to a shared path if its content depends on the
      configuration.
- [ ] Every include of a per-configuration generated file points to the
      corresponding `$<CONFIG>` folder.
- [ ] The CI builds and tests **with a multi-config generator** (Visual Studio
      on Windows), not only with Ninja: it is the generator the job that
      publishes the installer uses.
- [ ] The failure can be reproduced without Visual Studio: `Ninja Multi-Config`
      reproduces the same semantics on any system.

### 14.6 Instance Log

| # | Location | Operation | Tool | Fix Applied | Commit |
|---|-----------|-----------|-------------|--------------|--------|
| 1 | `FunshiEngineGL/CMakeLists.txt` (`file(GENERATE)` of `RutasPluginsMods.h`) | Generate the path of the mod system's test libraries | CMake `file(GENERATE)` with a multi-config generator | The header is generated in `generated/$<CONFIG>/` and the test's include points to that folder (Pattern R18) | `fix(cmake): generar por configuracion las rutas de los plugins de prueba` |

---

## 15. Eleventh concept: **A type declared with a class-key different from its definition's produces two different symbols**

### 15.1 Pattern

In MSVC, the *class-key* (`class` or `struct`) a type is declared with is part
of the symbol name the compiler generates: `struct Mesh` mangles as `PEBUMesh`
and `class Mesh` as `PEBVMesh`, even though the type is the same and the members
identical.

When one header **forward-declares** the type with one key and another header
**defines** it with the other, each compilation unit sees a different
declaration and generates a different symbol for the same function. The
definition and the reference no longer match and linking fails.

GCC and Clang do not distinguish the class-key: the symbol name is the same in
both units and linking works. That is why the failure is exclusive to Visual
Studio, and a green CI on Linux says nothing about the Windows build.

### 15.2 Symptoms

- **Linking** fails with `LNK2019`, with the symbol in mangled and demangled
  form, and the difference shows in the key:

  ```
  funshi_engine.lib(SceneRenderer.obj) : error LNK2019: unresolved external symbol
    "public: bool __cdecl MeshRenderer::intentarRenderMesh(class GameObject *,
     struct Mesh const *, ...)"
    (?intentarRenderMesh@MeshRenderer@@QEAA_NPEAVGameObject@@PEBUMesh@@...@Z)
  ```

  The real definition of the same method mangles as `PEBVMesh`: the same
  method, two names.
- Everything **compiles**: there is no compile error, the mismatch only shows
  when linking.
- The build with **GCC or Clang** links without problems, with the same code.
- With MSVC, the warning that anticipates it is **C4099** ("type name first seen
  using 'class' now seen using 'struct'"), and it comes out at **warning level
  4**: at the default level it does not show up.

### 15.3 Cause

A forward declaration written with a class-key different from the
definition's. Standard C++ requires redeclaring a type with the same class-key;
GCC and Clang accept it as an extension without warning, MSVC diagnoses it
(C4099) but only with `/W4`, and even then the symbol has already come out with
the wrong key.

The effect depends on **which unit sees which declaration**: the unit where the
forward declaration is read first generates the symbol with the forward
declaration's key, and the one that first sees the real definition generates
it with the definition's key. Hence the same method shows up under two names.

### 15.4 Canonical fix (Pattern R19 — declare each type with the same class-key in the definition and in the forward declaration)

1. The **forward declaration** uses the same class-key as the definition:

   ```cpp
   // Assets/Mallas/Mesh.h
   struct Mesh { ... };

   // Rendering/Mallas/MeshRenderer.h
   struct Mesh;   // igual que en la definición, no "class Mesh;"
   ```

2. **The compiler warns and the warning is an error**, so the mismatch cannot
   slip through:

   ```cmake
   if(MSVC)
     # C4099: el tipo se vio antes como "class" y ahora como "struct".
     check_cxx_compiler_flag("/we4099" FUNSHI_AVISO_CLASS_KEY)
     if(FUNSHI_AVISO_CLASS_KEY)
       add_compile_options($<$<COMPILE_LANGUAGE:CXX>:/we4099>)
     endif()
   else()
     # Mismo desajuste, visto por GCC y Clang.
     check_cxx_compiler_flag("-Werror=mismatched-tags" FUNSHI_AVISO_CLASS_KEY)
     if(FUNSHI_AVISO_CLASS_KEY)
       add_compile_options($<$<COMPILE_LANGUAGE:CXX>:-Werror=mismatched-tags>)
     endif()
   endif()
   ```

   With the warning as an error, the inconsistency shows up **when compiling**
   and not as an LNK2019 when publishing the installer.

3. When the failure shows up on a specific symbol, compare the demangled name of
   the reference with the definition's: if they only differ in the class-key
   (`struct` versus `class`), the mismatch is in a forward declaration.

### 15.5 Mitigation checklist

- [ ] Every forward declaration (`class X;` / `struct X;`) uses the same
      class-key as the type's definition.
- [ ] The Windows build with MSVC is part of the CI, or warning C4099 is enabled
      as an error: a link failure that only shows up with Visual Studio is not
      caught by a CI that only builds with Ninja.
- [ ] The CI builds the **full engine** (not just the headless suites) with at
      least one compiler that links: an `LNK2019` only shows when linking.
- [ ] When comparing two symbol names, look at the **class-key**: two names that
      differ only in `struct`/`class` are the same type with two different
      declarations.

### 15.6 Instance Log

| # | Location | Operation | Tool | Fix Applied | Commit |
|---|-----------|-----------|-------------|--------------|--------|
| 1 | `FunshiEngineGL/src/Rendering/MeshRenderer.h` (`Mesh`, `Image`) and `FunshiEngineGL/src/Rendering/DibujoModelo.h` (`Mesh`) | Drawing meshes with the modern pipeline | MSVC (Visual Studio) when linking `funshi_engine` | The forward declarations use `struct`, like the definition, and C4099 becomes a compile error (Pattern R19) | `fix(render): declarar Mesh e Image con el mismo class-key que su definicion` |
| 2 | `FunshiEngineGL/src/Objetos/Componentes/RigidBody/RigidBody.h` (`btDefaultMotionState`) | Bullet physics body | Compiler warning when enabling `-Werror=mismatched-tags` (GCC) and `/we4099` (MSVC) | The forward declaration uses `struct`, which is the class-key Bullet defines the type with (Pattern R19) | `fix(fisicas): declarar btDefaultMotionState con el class-key de bullet` |

---

## 16. Twelfth concept: **The name of a persisted type depends on the compiler**

### 16.1 Pattern

`typeid(x).name()` does not return the type's name: it returns a
**compiler-specific opaque string**. In MSVC it is the readable name with the
class-key prefix (`"class Transform"`, `"struct Color"`); in GCC and Clang it
is the *mangling* (`"9Transform"`, `"N6Objetos10Componentes6ColorE"`), which
can only be read once demangled with `__cxa_demangle`.

When that name is **persisted** (in a prefab, a scene, a catalog), the artifact
is tied to the compiler that wrote it. And when it is **compared** against a
literal (`"Transform"`), the result depends on the platform: on Linux it
matches, on Windows it does not.

The readable name of a type, whatever the compiler, is the last component of
its *fully-qualified* name: `Objetos::Componentes::Transform` → `Transform`.

### 16.2 Symptoms

- On Windows, a loaded prefab **does not keep the position** of its
  `Transform`: the object's `Transform` is not the one that was loaded,
  **another** one is created and the saved position stays in the original
  (0, 0, 0).
- With the same scene, the tests **pass on Linux and fail on Windows**.
- A component whose name contains an `E` or starts with `E` disappears when
  saved: manually trimming GCC's *mangling* ("up to the final `E`") truncates
  it (`"SpriteRenderer"` → `"SpriteRender"`) or leaves it empty
  (`"EsfereCollider"` → `""`), and with the empty name the **whole** prefab is
  lost.
- An artifact written on one platform cannot be read on the other.

### 16.3 Cause

The code took `typeid(...).name()` as if it were a readable and stable type
name, and compared it with literals or with a name **parsed by hand** from the
*mangling*. Three chained failures:

1. **Class-key prefix**: MSVC writes `"class Transform"`; the comparison
   against `"Transform"` fails and the special case for `Transform` is never
   reached.
2. **Namespace**: the *fully-qualified* name is not the key a component is
   registered with in the catalog.
3. **Manual parsing of the *mangling***: trimming at the letter `E` (the
   terminator of GCC's *mangling*) truncates the names that contain it.

### 16.4 Canonical fix (Pattern R20 — a single helper produces the persisted name)

A `nombreSimpleTipo()` helper in `Herramientas/TypeUtils` centralizes the
normalization:

1. demangling (in GCC and Clang) or as is (in MSVC);
2. it strips the class-key prefix (`class `, `struct `, `union `, `enum `),
   also when the name comes from a file written by another platform;
3. it keeps the last namespace component (`rfind("::")`).

That helper is used **both when writing and when reading**, and **both when
comparing and when displaying**. A raw `typeid().name()` is never persisted,
and nothing is ever compared against a literal without going through the
helper.

A detail that makes the helper fail silently: `find_last_of("::")` looks for a
**character**, not a substring → for the namespace separator you have to use
`rfind("::")`.

### 16.5 Mitigation checklist

- [ ] No `typeid(...).name()` is persisted or compared without going through
      `nombreSimpleTipo()`.
- [ ] The helper is the **only** point where the name is decided: writing and
      reading use the same function.
- [ ] The catalog recognizes a component by its simple name; if it accepts
      other forms, it is through normalization, not literal comparison.
- [ ] The CI runs the headless suites on **Windows** as well as on Linux: this
      kind of failure is not visible in a Linux-only CI.
- [ ] There is a test that checks that the written name can be read on the
      other platform.

### 16.6 Instance Log

| # | Location | Operation | Tool | Fix Applied | Commit |
|---|-----------|-----------|-------------|--------------|--------|
| 1 | `FunshiEngineGL/src/Objetos/Prefab.cpp` (prefab writer and reader) | Save and load a prefab with components | MSVC (Visual Studio) when running `prefab-tests` | The component's name is normalized with `nombreSimpleTipo()` when writing and reading (Pattern R20) | `fix(prefabs): persistir el nombre de tipo con un helper portable` |
| 2 | `FunshiEngineGL/src/Objetos/Componentes/CatalogoComponentes.cpp` | Look up a component by its name | MSVC (Visual Studio) | The lookup normalizes the received name before comparing (Pattern R20) | `fix(prefabs): persistir el nombre de tipo con un helper portable` |
| 3 | `FunshiEngineGL/src/Objetos/GameObject.cpp` (`serializeEntityComponents`, `getComponentByName`) | Serialize a scene and look up a component by name | MSVC (Visual Studio) | Both paths use the type's simple name (Pattern R20) | `fix(prefabs): persistir el nombre de tipo con un helper portable` |
| 4 | `FunshiEngineGL/src/Objetos/ClonadorObjetos.cpp` | Clone an object with its components | MSVC (Visual Studio) | The cloner identifies components by their simple name (Pattern R20) | `fix(prefabs): persistir el nombre de tipo con un helper portable` |
| 5 | `FunshiEngineGL/src/Comandos/AgregarComponenteComando.cpp` | Name the component added from the catalog | MSVC (Visual Studio) | The component's name is obtained with the helper (Pattern R20) | `fix(prefabs): persistir el nombre de tipo con un helper portable` |

---

## 17. Thirteenth concept: **A third-party library built without RTTI invalidates `dynamic_cast`**

### 17.1 Pattern

A library compiled **without type information** (`/GR-` in MSVC, `-fno-rtti` in
GCC and Clang) emits its virtual method tables **without a pointer to
typeinfo**. The runtime's `dynamic_cast` reads that pointer from the table: if
it is null, the process aborts with an *access violation* inside the routine
that implements the cast (`__RTDynamicCast`, in VCRUNTIME140.dll).

The Bullet package vcpkg installs is built that way on purpose: the `rtti`
feature is **inverted** and, without it, the port passes
`-DUSE_MSVC_DISABLE_RTTI=ON`. On Linux both the system package and vcpkg's use
RTTI, so the same code works there and the failure only shows up on Windows.

### 17.2 Symptoms

- A test that passes on Linux aborts on Windows with `0xC0000409` (fast-fail),
  triggered by an earlier *access violation* `0xC0000005` inside
  VCRUNTIME140.dll.
- The runtime prints "Access violation - no RTTI data!".
- The crash happens **exactly** at the first `dynamic_cast` on an object of the
  library: the previous check passes and the next one never runs.
- The same `dynamic_cast` in the engine (not in the test) crashes the real
  application on Windows.

### 17.3 Cause

The engine identified Bullet's collision shapes with `dynamic_cast`
(`btCompoundShape`, `btBoxShape`, `btConvexHullShape`). With Bullet built
without RTTI, that cast reads a null typeinfo.

### 17.4 Canonical fix (Pattern R21 — identify by the library's own type, not by RTTI)

Bullet provides the **shape type** for exactly that: an integer each class sets
in its constructor and that `getShapeType()` returns (`BOX_SHAPE_PROXYTYPE`,
`COMPOUND_SHAPE_PROXYTYPE`, `CONVEX_HULL_SHAPE_PROXYTYPE`; the enumeration has
had those names without a prefix since Bullet 3.09, and earlier versions used
`BT_SHAPE_*` macros).

The `TiposShapeBullet` helper (in `Objetos/Componentes/Colliders`) recognizes
each class by its proxy type and returns `nullptr` when it does not match, so
the `static_cast` that follows is safe. No `dynamic_cast` on a Bullet type
remains.

If Bullet's RTTI is still needed, vcpkg exposes it with the inverted feature
`bullet3[rtti]`.

### 17.5 Mitigation checklist

- [ ] No `dynamic_cast` (or `typeid`) on a type from a third-party library that
      may come compiled without RTTI.
- [ ] Type identification uses the library's own API.
- [ ] The CI builds and **links** the engine with MSVC and runs the suites: this
      failure is not visible in a Linux-only CI.
- [ ] There is a test that checks that identification recognizes each class and
      rejects the others.

### 17.6 Instance Log

| # | Location | Operation | Tool | Fix Applied | Commit |
|---|-----------|-----------|-------------|--------------|--------|
| 1 | `FunshiEngineGL/src/Objetos/Componentes/Colliders/MallaCollider.cpp` | Draw the hull of a mesh collider | MSVC (Visual Studio) | The hull is identified with `TiposShapeBullet::comoCascoConvexo()` (Pattern R21) | `fix(fisicas): identificar las shapes de Bullet sin RTTI` |
| 2 | `tests/TilemapTests.cpp` | Check the compound shape of the tilemap collider | MSVC (Visual Studio) | The shapes are identified with `TiposShapeBullet` (Pattern R21) | `fix(fisicas): identificar las shapes de Bullet sin RTTI` |

---

## 18. Fourteenth concept: **A length read from the binary used as an allocation size**

### 18.1 Pattern

The engine serializes each data block preceded by its length: a script's path,
a clip's name, the number of values in a reflected field. That length is
**controlled by the file**: if the file is corrupt or misaligned, the value can
be huge.

Using it as is as an allocation size makes `std::string::resize` throw
`std::length_error` (above the maximum of `size_t`) or `bad_alloc` exhaust the
memory (below it). Both exceptions end in `std::terminate`: the engine
**aborts** instead of rejecting the file.

### 18.2 Symptoms

- The engine dies when loading a scene, a project or a script: `terminate
  called after throwing an instance of 'std::length_error'`, with no useful
  trace.
- It only happens with damaged files; with valid files it is never seen.
- The failure looks random: it depends on which byte of the file ended up
  misaligned.

### 18.3 Cause

The length was read from the file and passed directly to `resize` or to the
`std::vector` constructor, without a bound or a check against the content left
in the stream.

### 18.4 Canonical fix (Pattern R22 — bound the length and check it against the remaining content)

Every length or count read from disk is validated with **two** filters:

1. **A bound per data type** (path, name, text, number of elements), in a single
   shared place: `Herramientas/LimitesSerializacion.h`.
2. **The remaining content**: the length cannot announce more bytes than are
   left in the file.

Invalid data **stops reading the object with a clear error** (the stream is
marked as failed and the caller gives up) and the process stays alive.

The `leerLongitud` helper centralizes the operation:

```cpp
LimitesSerializacion::leerLongitud(archivo, longitud,
                                    LimitesSerializacion::kRuta, 1, 0);
```

The last parameter is the minimum allowed: `1` for a text (it cannot be empty)
and `0` for a count (a collection can be empty).

### 18.5 Mitigation checklist

- [ ] Every length or count read from disk goes through `leerLongitud`.
- [ ] The bound depends on the data's **type**; it is not a single number.
- [ ] Invalid data stops the read with an error; it never aborts.
- [ ] There is a headless test that writes a file with absurd lengths and checks
      that the read stops and the process stays alive.

### 18.6 Instance Log

| # | Location | Operation | Tool | Fix Applied | Commit |
|---|-----------|-----------|-------------|--------------|--------|
| 1 | `FunshiEngineGL/src/Objetos/Componentes/Script.cpp` | Read the source path and the class name of a serialized script | GCC/Clang and MSVC | The three lengths are read with `leerLongitud` (Pattern R22) | `fix(serializacion): acotar las longitudes leidas del binario` |
| 2 | `FunshiEngineGL/src/Objetos/Componentes/AudioSource.cpp` | Read the clip name of an audio source | GCC/Clang and MSVC | The length is read with `leerLongitud` (Pattern R22) | `fix(serializacion): acotar las longitudes leidas del binario` |
| 3 | `FunshiEngineGL/src/Behaviour/Reflection/BehaviourReflection.cpp` | Read a behavior's value tree (names, counts, groups) | GCC/Clang and MSVC | Bounded lengths, bounded element count and a nesting limit (Pattern R22) | `fix(serializacion): acotar las longitudes leidas del binario` |

---

## 19. Fifteenth concept: **The tag of a saved value stops matching its field**

### 19.1 Pattern

A serialized value stores **its type** next to the data. If the field's type
changes in the code (a text that becomes an integer, a list that becomes a
group), the file keeps the old tag: the saved value and the tag the code
expects no longer match.

The `std::variant` that wraps the data only allows **one** active alternative.
Reading it with the type the code expects throws `std::bad_variant_access`.

### 19.2 Symptoms

- The engine aborts **inside the interface render** (the `std::get` runs while
  drawing the inspector panel): `terminate called after throwing an instance
  of 'std::bad_variant_access'`.
- The failure shows up when opening a scene saved before a type change in a
  script, not when saving.
- The process dies instead of discarding the data that is no longer valid.

### 19.3 Cause

When matching the saved values to the script's fields, the engine kept the
value as is, including its tag. Matching is by name (on purpose, to survive
reorderings), but it did not check that the type of the saved value was the
one the field declares.

### 19.4 Canonical fix (Pattern R23 — when the saved type is not the field's type, the default value is used)

When matching, if the saved value's tag does **not** match the current field's,
the saved value is discarded and the field's default value is used: data that
can no longer be reinterpreted is not carried along.

The general rule: **the tag rules over the data**. The saved value is only kept
while its type is still valid.

As a second barrier, the Inspector must not read the `variant` with a blind
`std::get`: access is done on the type the tag declares.

### 19.5 Mitigation checklist

- [ ] Matching by name also checks the type.
- [ ] A value whose type is no longer valid is replaced by the field's default
      value.
- [ ] No `std::get` on a `variant` whose active alternative has not been checked
      first.
- [ ] There is a headless test that matches a saved value with a type different
      from the field's and checks that access does not throw.

### 19.6 Instance Log

| # | Location | Operation | Tool | Fix Applied | Commit |
|---|-----------|-----------|-------------|--------------|--------|
| 1 | `FunshiEngineGL/src/Behaviour/Reflection/BehaviourReflection.cpp` | Match the scene's value tree to the script's fields | GCC/Clang and MSVC | If the tag does not match, the field's default value is used (Pattern R23) | `fix(reflexion): el valor guardado con otro tipo no se arrastra` |

---

## 20. Sixteenth concept: **A `continue` skips the iterator's advance and the loop never ends**

### 20.1 Pattern

In a loop that walks a linked list, the advance to the next element is usually
written **at the end of the body**. A `continue` inside the body skips that
advance: the loop goes back to the condition with the **same** element and never
makes progress.

### 20.2 Symptoms

- The application hangs (does not finish) in a specific operation.
- The loop repeats the same work: the same resource is seen being created and
  destroyed over and over.
- The hang depends on state (whether the condition that triggers the
  `continue` holds), so it does not always show up.

### 20.3 Cause

The iterator's advance was at the end of the `while` body, and an inner guard
used `continue` to skip it.

### 20.4 Canonical fix (Pattern R24 — the advance goes in the increment clause)

The iterator's advance is written in the `for`'s **increment clause**. That way,
no statement in the body can skip it: `continue` moves to the next iteration,
which advances the iterator by construction.

```cpp
for (auto* pos = lista->first(); pos && pos->getElement();
     pos = (pos != lista->last()) ? lista->next(pos) : nullptr) {
    ...
}
```

In addition, the guard that means "there is no backend" is evaluated **before**
creating or binding resources: leaving the loop halfway through an operation
leaves the graphics state half done.

### 20.5 Mitigation checklist

- [ ] Loops over the engine's lists advance in the increment clause.
- [ ] No `continue` in a loop with a manual advance at the end of the body.
- [ ] Guards that leave the loop are evaluated before touching resources.
- [ ] When the failure depends on state, there is a headless test or a probe
      that reproduces it deterministically.

### 20.6 Instance Log

| # | Location | Operation | Tool | Fix Applied | Commit |
|---|-----------|-----------|-------------|--------------|--------|
| 1 | `FunshiEngineGL/src/Rendering/SceneRenderer.cpp` | Draw the camera previews in the editor | GCC/Clang and MSVC | The advance goes in the `for`'s increment clause and the guard is evaluated before creating the render target (Pattern R24) | `fix(render): el avance del iterador no puede quedar detras de un continue` |

---

## 21. Seventeenth concept: **An availability check weaker than the initialization behind it**

### 21.1 Pattern

A subsystem loads functions through pointers (OpenGL, Vulkan, a driver) and
exposes two things: the result of the load (which functions were resolved) and
an availability query. If the query checks **less** than the load, there is a
state in which the load failed and the query says everything is fine.

### 21.2 Symptoms

- A failure that only shows up on machines with a particular driver: the engine
  follows the drawing path and calls a **null** function pointer.
- The symptom does not point at the subsystem: the crash happens inside the null
  call, far from the cause.

### 21.3 Cause

The load checked the thirty pointers the engine uses, but the availability
query looked at **only one**.

### 21.4 Canonical fix (Pattern R25 — the availability query is the result of the load)

The load stores its result in a variable and the query returns it as is. The
two answers cannot disagree.

```cpp
inline bool inicializado = false;

inline bool init() {
    // ... carga de las funciones ...
    inicializado = pfnA && pfnB && /* todas las que se usan */;
    return inicializado;
}

inline bool available() { return inicializado; }
```

### 21.5 Mitigation checklist

- [ ] The availability query returns the result of the load, not a partial
      check of its own.
- [ ] Every function loaded through a pointer is checked before use.
- [ ] An "unavailable" state is checked **before** creating or binding
      resources.

### 21.6 Instance Log

| # | Location | Operation | Tool | Fix Applied | Commit |
|---|-----------|-----------|-------------|--------------|--------|
| 1 | `FunshiEngineGL/src/Rendering/Backend/GLFuncs.h` | Decide whether the OpenGL backend can draw | GCC/Clang and MSVC | `available()` returns the result of `init()`, which requires all thirty functions (Pattern R25) | `fix(render): la disponibilidad del backend comprueba todas las funciones` |

---

## 22. Eighteenth concept: **A framebuffer that is not cleared discards what is drawn**

### 22.1 Pattern

A renderer draws onto the window's framebuffer and trusts its initial
contents: it does not clear color or depth and expects the driver to leave the
depth buffer at 1.0 (the value that makes the depth test let everything drawn
pass).

Not every driver guarantees it. When the initial value is not 1.0, the depth
test (`LESS`) rejects **every** fragment: neither the sky nor the geometry is
visible, and the window stays black.

### 22.2 Symptoms

- The exported game's window opens completely black; the same scene looks
  fine in the editor.
- The log says nothing: no error or exception, just black pixels.
- The failure depends on the machine: on one driver the buffer does start at
  1.0 and the scene appears; on another it does not.

### 22.3 Cause

The exported game's loop did not clear the framebuffer. The editor did
(`clearScreen` at the start of the frame), so the same engine, with two entry
points, had one that cleared the frame and one that did not.

### 22.4 Canonical fix (Pattern R26 — the frame starts clean)

Every frame starts by clearing color and depth, with the color that comes from
the appearance profile. The clearing lives in a shared helper
(`FondoEscena::limpiar`) so that the editor and the exported game start the
frame the same way:

```cpp
inline void limpiar(Rendering::Backend::IRenderBackend& backend,
                    const Apariencia& apariencia) {
    float fondo[3];
    color(apariencia, fondo);
    backend.setClearColor(fondo);
    backend.clearScreen(nullptr);
}
```

### 22.5 Mitigation checklist

- [ ] Every frame starts with a clear of color **and** depth.
- [ ] The clear color comes from the appearance profile (a single source), not
      from a loose value repeated in two entry points.
- [ ] The editor and the exported game use the same clearing helper.

### 22.6 Instance Log

| # | Location | Operation | Tool | Fix Applied | Commit |
|---|-----------|-----------|-------------|--------------|--------|
| 1 | `FunshiEngineGL/src/Runtime/main_juego.cpp` | Clear the framebuffer at the start of the exported game's frame | Screenshot + pixel readback (`glReadPixels`) | The frame clears color and depth with `FondoEscena::limpiar` before `scene->gameScene()` (Pattern R26) | `fix(export): el juego exportado limpia el frame antes de dibujar` |

---

## 23. Nineteenth concept: **What only another tool compiles, nobody compiles**

### 23.1 Pattern

A translation unit that the engine's build leaves out (because it is the entry
point of another tool, which generates its own project) ends up compiled
nowhere: not in the suite, not in the CI, not in the working build. Its errors
only show up when the user exports, with the toolchain of the platform being
exported to.

If, in addition, the generated project inherits the engine build's flags (for
example the sanitizers, which the export toolchain does not ship), the failure
goes from "does not compile" to "does not link".

### 23.2 Symptoms

- The suite is green and the CI is green, and the exported game does not
  compile.
- The errors are in the exporting platform's block (`#ifdef _WIN32`), so they
  are not even visible on Linux.
- Linking fails with `cannot find -lasan`: the generated project enabled the
  sanitizers the engine enables by default.

### 23.3 Cause

`src/Runtime/main_juego.cpp` was left out of the engine library
(`list(REMOVE_ITEM SOURCES ...)`) and only the project generated by the
exporter compiled it. Nobody compiled that unit in the CI, so its errors piled
up silently; and the generated project inherited `ENABLE_ASAN=ON`, which the
MinGW toolchain does not support.

### 23.4 Canonical fix (Pattern R27 — what only another tool compiles, compile it in the engine too)

- The engine compiles the unit in its own target (without linking), in every
  build: `runtime-compile-check` compiles `src/Runtime/main_juego.cpp` with the
  same headers and definitions as the game binary.
- The tool that generates the project declares the flags it needs: the exported
  project forces `ENABLE_ASAN=OFF`, because the sanitizers belong to the
  engine's working build, not to the export.

```cmake
if(NOT BUILD_RUNTIME)
    add_library(runtime-compile-check OBJECT ${SRC_DIR}/Runtime/main_juego.cpp)
    target_link_libraries(runtime-compile-check PRIVATE funshi_engine glfw)
endif()
```

### 23.5 Mitigation checklist

- [ ] Every unit that an external target compiles has a target in the engine's
      build that compiles it (compiling is what catches the errors; linking
      only adds the symbol ones).
- [ ] The generated project declares its flags (sanitizers, build type) instead
      of inheriting the working build's by accident.
- [ ] That target is part of the CI on both platforms: the exporting platform's
      error is only visible there.

### 23.6 Instance Log

| # | Location | Operation | Tool | Fix Applied | Commit |
|---|-----------|-----------|-------------|--------------|--------|
| 1 | `FunshiEngineGL/src/Runtime/main_juego.cpp` | Compile the exported game's entry point on Windows | GCC (MinGW) | The runtime is compiled in the engine's `runtime-compile-check` target, which the CI builds on Linux and Windows (Pattern R27) | `ci: el runtime del juego exportado se compila en el build del motor` |
| 2 | `FunshiEngineGL/src/Exportador/GameExporter.cpp` | Link the exported game's binary with the MinGW toolchain | CMake + GCC (MinGW) | The generated project forces `ENABLE_ASAN=OFF`: the link asked for `libasan`, which the toolchain does not ship (Pattern R27) | `fix(export): el juego exportado enlaza con el toolchain de la plataforma` |

---

## 24. Twentieth concept: **The result of an operation is only drawn while the operation runs**

### 24.1 Pattern

An interface panel starts a long operation (compile, export, package) and,
while it lasts, draws its progress and its log. When it finishes, the
operation writes its result (success or error) into a field and **turns off the
"in progress" flag**. The panel draws whatever that flag decides: with the flag
off it draws the form again, and the message —the only trace of what
happened— is left in a field nobody reads anymore.

The result is that a failure looks exactly like a click that did nothing. And
if the operation never even started (because it was missing some data), the
user has no way of knowing: the log does not say so either, because the
operation never announced itself.

### 24.2 Symptoms

- When the button is pressed, the interface "does nothing": the form is still
  there, with no progress and no error.
- The engine log shows no trace of the operation (it never started) or shows
  that it started but does not say how it ended.
- The same failure always reproduces along the same path (for example, only
  when the editor was started with a particular parameter).

### 24.3 Cause

Two things together:

1. The panel decides what to draw with the "in progress" flag instead of with
   the operation's state: the final result has no phase of its own and is lost
   as soon as the operation ends.
2. The data the operation needs (the project to export from) only arrived
   through the interactive path (choosing the project in the menu). On the
   other paths —for example, starting the editor with the project already
   given— the panel received it empty, so the operation was rejected before
   starting, and the reason was lost with it.

### 24.4 Canonical fix (Pattern R28 — the result is kept and shown)

The operation's state lives in a domain class, with no interface, with
explicit phases; the panel draws what the phase says:

```cpp
enum class Fase { Configuracion, Exportando, Resultado };
enum class Resultado { Pendiente, Exito, Error };
```

- `finalizar(exito, mensaje)` leaves the phase at `Resultado` and **keeps** the
  message: the panel has a view for that state and draws the reason (in green
  or in red) until the user closes it.
- The preconditions are checked **before** starting, and their failure leaves
  the reason in the state (not in a `return` that takes the text with it).
- The data the operation needs is propagated through every path that can open
  it: the project manager reflects it in the menu bar also when the project is
  resolved at startup, not only when the user picks it by hand.
- The operation announces itself in the log (stdout) when it starts: that way,
  "did it start?" is answered from the log and not from the impression the
  interface gives.

### 24.5 Mitigation checklist

- [ ] The operation's state has a "finished" phase that survives the end, with
      the result (success/error) and the reason.
- [ ] The message is drawn in **every** phase where it exists, not only while
      the operation runs.
- [ ] The preconditions are checked before starting and their reason stays in
      the state, in view.
- [ ] The data the operation needs arrives through every path that can open it
      (startup with parameters, project change, etc.).
- [ ] The operation leaves a trace in the log when it starts and when it ends.

### 24.6 Instance Log

| # | Location | Operation | Tool | Fix Applied | Commit |
|---|-----------|-----------|-------------|--------------|--------|
| 1 | `FunshiEngineGL/src/GUI/Export/ExportDialog.cpp` and `FunshiEngineGL/src/Proyectos/GestorDeProyectos.cpp` | Export the standalone game from the export dialog | Editor session log (no `[Exporter]` trace) + local probe replicating the dialog's flow | The state moves to `EstadoExportacion` with a result phase and the reason always visible; the manager reflects the project in the menu bar also when starting with `--proyecto` (Pattern R28) | `fix(exportacion): el proyecto llega al dialogo y el resultado no se pierde` |
| 2 | `FunshiEngineGL/src/Exportador/GameExporter.cpp` and `FunshiEngineGL/src/FileManager/Proceso.cpp` | Export the standalone game: the build output was lost (it was only printed to the editor's terminal) | Build watched in the terminal during the export (the user could not review it afterwards) | The export leaves its trace in its own file (`logs/Exportacion_*.log`) and the final message gives the path; the build stages are appended to the same file instead of overwriting each other (Pattern R28) | `feat(exportacion): la traza de la exportación queda en un archivo` |

---

## 25. Twenty-first concept: **A library's dependencies are dependencies of whoever uses it**

### 25.1 Pattern

A binary that ships its libraries with it has to ship not only the ones it
imports but **all the ones imported by the ones it imports**. The closure is
transitive: if A imports B and B imports C, the package needs A, B and C.

Copying only the first level (the executable's import table) leaves the package
incomplete: the game starts and fails when asking for the second dependency.

### 25.2 Symptoms

- The exported game starts and the system asks for a library that is not in the
  folder (typically `zlib1.dll` or `libminizip-1.dll`, requested by the model
  library).
- The libraries the executable imports directly **are** in the folder: the
  error does not come from the copy, it comes from what was missing.
- The failure reproduces on any machine; it does not depend on the environment.

### 25.3 Cause

The dependency copier copied what the executable imported, without looking at
what those DLLs import. On Windows, third-party libraries (assimp) are linked
against system libraries (zlib, minizip): the linker leaves those dependencies
in the DLL that uses them, not in the executable, so they do not appear in its
import table.

### 25.4 Canonical fix (Pattern R29 — the dependency closure is transitive)

- The executable is read as what it is: a PE with its import table, from which
  come the exact names (with their version) of the DLLs it requests.
- The closure is computed **recursively**: for each copied DLL, its imports are
  read and copied too, with a set of visited ones so as not to repeat or loop.
- The DLLs the system provides are not copied (the operating system has them),
  and the ones that cannot be found are reported in the log: the game will ask
  for them at startup.

### 25.5 Mitigation checklist

- [ ] Dependencies are read from the binary (not from a hand-written list that
      goes stale with every version of the libraries).
- [ ] The closure is transitive: the imports of each copied DLL are walked too.
- [ ] There is a set of visited ones (it avoids cycles and repeated work).
- [ ] System DLLs are not copied, nor the ones that would shadow the system's
      version (for example, a software `opengl32.dll` instead of the driver's).
- [ ] Whatever is not found is reported in the log.

### 25.6 Instance Log

| # | Location | Operation | Tool | Fix Applied | Commit |
|---|-----------|-----------|-------------|--------------|--------|
| 1 | `FunshiEngineGL/src/Exportador/GameExporter.cpp` | Package the exported game with the DLLs it needs | Running the exported `.exe` (it asks for `zlib1.dll` and `libminizip-1.dll`) + `objdump -p` of the executable and of the copied DLLs | `ImportacionesPE` (reads the import table) + transitive dependency closure (Pattern R29) | `fix(export): el juego exportado lleva sus dependencias` |

---

## 26. Twenty-second concept: **Two operations that compile need their own working directory**

### 26.1 Pattern

When an operation compiles, it writes into a working directory. If that
directory has a fixed name (for example, `<salida>_build`), two overlapping
operations share the same place: the second one empties the directory while the
first one compiles, and the first one fails with build errors that have nothing
to do with the code it is compiling.

The characteristic symptom: `fatal error: opening dependency file ... No such
file or directory` on files that do exist, and errors on files that the change
being made **did not** touch.

### 26.2 Symptoms

- An export fails halfway through the build, with "dependency file" errors on
  files that exist and that nobody touched.
- The export works if you wait for the other one to finish, and fails if they
  are launched at the same time.
- The errors point at files unrelated to the change: the failure looks like it
  comes from the code being compiled, and it does not.

### 26.3 Cause

The build directory was derived from the output's name with a fixed suffix,
and the export emptied it (`remove_all`) when starting. With two simultaneous
exports (the editor's and a probe, for example), the second one deletes the
first one's directory while it compiles.

### 26.4 Canonical fix (Pattern R30 — each operation that compiles, with its own directory)

- The build directory **belongs to each operation** and is created
  **atomically** (`create_directory`, which fails if it already exists), so two
  processes exporting at the same time do not get the same name.
- It lives in the **system's temporary folder**: it is disposable, and leftovers
  from failed exports do not pile up there.
- The export deletes it when it finishes successfully; if it fails, the
  directory stays in the temporary folder (which the system cleans on its own).

### 26.5 Mitigation checklist

- [ ] No operation that compiles uses a working directory with a fixed name.
- [ ] The directory is reserved atomically (creating the directory is what
      decides who uses it).
- [ ] The directory is disposable (temporary) and leaves no leftovers in the
      user's folder.
- [ ] When a working directory is deleted, it is first checked that no other
      operation is using it.

### 26.6 Instance Log

| # | Location | Operation | Tool | Fix Applied | Commit |
|---|-----------|-----------|-------------|--------------|--------|
| 1 | `FunshiEngineGL/src/Exportador/GameExporter.cpp` | Export the standalone game (two exports at once) | Export log (`logs/Exportacion_*.log`): `opening dependency file ... No such file or directory` errors on several files | `GameExporter::directorioBuildTemporal()`: its own directory, reserved atomically, in the system's temporary folder (Pattern R30) | `fix(exportacion): cada exportacion compila en su propio directorio` |

---

## 27. Twenty-third concept: **The system's file clipboard is not text**

### 27.1 Pattern

The operating system's clipboard holds **files**, not text, and each platform
stores them in a different format:

- **Windows**: a `CF_HDROP`, that is, a `DROPFILES` block with a header (the
  list's offset and two flags) and the list of paths in ANSI or UTF-16
  terminated by a double null. It is a **binary format with its own
  structure**, not a string.
- **Linux**: a `text/uri-list`, that is, text with one `file://` URI per line
  (with percent-escaped characters in the name).

The "clipboard text" read that most windowing libraries provide does not reach
the file clipboard: on Windows it returns empty or null when what is copied is
files, and on Linux it returns the URI, not the path.

### 27.2 Symptoms

- Pasting with `Ctrl+V` does nothing, even though the files are copied in the
  system's file explorer.
- The clipboard returns text that is not paths (`file:///home/...`) and the copy
  fails with "file not found".
- On Windows, a path with accents or with characters outside the basic plane
  arrives corrupted: the clipboard delivers them in UTF-16 and the engine works
  in UTF-8.

### 27.3 Cause

It assumed the file clipboard was plain text, like an editor's clipboard. It is
not: each operating system publishes its own format, and the one the Windows
shell publishes is binary.

### 27.4 Canonical fix (Pattern R31 — one reader per platform behind a contract)

- The domain **does not talk to the system API**: it asks a contract
  (`IServicioPortapapeles`) for the paths, and the implementation belongs to the
  platform.
- Each implementation **translates the system's format into a list of paths**:
  the `DROPFILES` block on Windows, the `text/uri-list` (and, as a fallback, the
  list of plain paths) on Linux.
- The translation lives in **pure functions** (a block of bytes or a string goes
  in and a list of paths comes out), so they are tested headless and on both
  platforms without needing a real clipboard.
- UTF-16 paths are **converted to UTF-8** when read: the engine works in UTF-8,
  and byte-by-byte path comparisons would fail if each one were measured in its
  own encoding.

### 27.5 Mitigation checklist

- [ ] Nobody calls "the clipboard text" expecting files.
- [ ] Each platform's format is in a pure, tested function, not spread across
      the code that uses it.
- [ ] Encoding conversion happens when **reading**, not when comparing.
- [ ] The "no clipboard" case (server with no desktop) degrades to a warning,
      not a failure.

### 27.6 Instance Log

| # | Location | Operation | Tool/OS | Fix Applied | Commit |
|---|-----------|-----------|---------------|--------------|--------|
| 1 | `FunshiEngineGL/src/FileManager/PortapapelesSistema.cpp` | Paste system files with `Ctrl+V` | Windows (`CF_HDROP`) / Linux (`text/uri-list`) | `IServicioPortapapeles` contract + one reader per platform + pure parsers in `PortapapelesParsers.h` (Pattern R31) | `feat(explorador): arrastrar y pegar archivos del sistema` |

---

## 28. Twenty-fourth concept: **The system's drop arrives outside the GUI frame**

### 28.1 Pattern

The windowing library delivers the file drop in its **event loop**, not in the
drawing frame. At that instant the view does not yet know which folder it is
showing, because the visible folder is frame data (the user chose it while
navigating).

### 28.2 Symptoms

- The dropped files land in a fixed folder, or in the folder that was open when
  the window was opened, and not in the one the user had in front of them.
- The view is modified from the system callback and the folder walk is
  invalidated halfway (ghost items, dangling pointers).
- The destination is decided at the drop site and the user cannot correct it.

### 28.3 Cause

It treated the drop callback as if it were a GUI frame: in it, the view's state
was queried and written to. But in the callback that state belongs to the
previous frame (or to none).

### 28.4 Canonical fix (Pattern R32 — the system enqueues, the view drains)

- The system service **enqueues** the paths and does not touch the view.
- The view **drains the queue in its frame**, which is when it knows the visible
  folder: the destination is computed there, with fresh data.
- The queue is the boundary between the system's event thread and the GUI
  frame, so it is protected (the system may deliver the drop from its own
  thread).

### 28.5 Mitigation checklist

- [ ] The system callback neither reads nor writes the view's state.
- [ ] An operation's destination is computed in the frame, not in the callback.
- [ ] The queue between the system and the GUI is protected if the threads
      differ.
- [ ] The system that delivers the events (window) and the one that consumes
      them (view) are separate pieces, with a contract between them.

### 28.6 Instance Log

| # | Location | Operation | Tool/OS | Fix Applied | Commit |
|---|-----------|-----------|---------------|--------------|--------|
| 1 | `FunshiEngineGL/src/FileManager/ReceptorDropGlfw.cpp` + `ContentFolderInterface::contentGUI()` | Drop files from the system's file explorer onto the editor window | GLFW (window drop) | `IServicioDrop` contract: the service enqueues and the view drains in its frame, where it knows the visible folder (Pattern R32) | `feat(explorador): arrastrar y pegar archivos del sistema` |

---

## 29. Change History

| Date | Author | Change |
|-------|-------|--------|
| 2026-09-27 | Gianfranco Ivan Enrique | Document created; instance log #1–3; template and checklist for agents defined. |
| 2026-10-04 | Gianfranco Ivan Enrique | Instance #4: the JVM's baked library was passed where JDK roots were expected and was always discarded. Checklist extended with the type of the baked data. |
| 2026-09-27 | Gianfranco Ivan Enrique | Added the second concept (Pattern R8, write rejected in the installation directory) with its instance log, following the crash when assigning a script in the installed binary. |
| 2026-09-27 | Gianfranco Ivan Enrique | Added the third concept (Pattern R9, misleading `tellg`/`seekg` offsets in text streams with CRLF) with its instance #1, following the bug of the "Scene" ghost objects (H-17). |
| 2026-09-27 | Gianfranco Ivan Enrique | Added the fourth concept (Pattern R10, `CREATE_UNICODE_ENVIRONMENT` required with UTF-16 blocks in `CreateProcessW`) with its instance #1, following error 87 when passing the vcvars environment/extra variable (H-3 level 2). |
| 2026-09-28 | Gianfranco Ivan Enrique | Added the fifth concept (Pattern R11, a loaded image locks its file on Windows) with its instance #1, following `ld`'s `Permission denied` when two objects used the same script (H-20). |
| 2026-09-28 | Gianfranco Ivan Enrique | Added instance #4 to the first concept: drop between panels (ShowFolder → BrowseFile and ShowFolder → ShowFolder, different folder) with explicit invalidation of the grid cache at origin and destination. |
| 2026-09-29 | Gianfranco Ivan Enrique | Added the sixth concept (Pattern R12, a Core Profile context rejects all drawing without a bound VAO) with its instance #1, following the gradient sky that was not drawn in a 4.6 core context. |
| 2026-10-04 | Gianfranco Ivan Enrique | Added the eighth concept (Pattern R14, a value baked at build time is valid on its machine and on no other) with its instances #1–#2, following the C++ scripts that did not compile in the installed package; recorded instance #5 of the second concept (per-user installation, without UAC). |
| 2026-10-03 | Gianfranco Ivan Enrique | Added the seventh concept (Pattern R13, a compatibility migration takes the engine's folders with it) with its instance #1, and recorded instance #4 of the second concept (Pattern R8, write rejected in the installation directory) following the startup log that was not written when installed in `Program Files`. |
| 2026-10-11 | Gianfranco Ivan Enrique | Added Pattern R15 (the native separator rules when comparing paths) to the pattern table: `std::filesystem` builds `\logs` on Windows and the tests compared against literals with `/`, which left 6 red checks only on windows-latest. |
| 2026-10-11 | Gianfranco Ivan Enrique | Added Pattern R16 (the `mtime` resolution depends on the toolchain, not the FS): the MinGW CRT reading comes from `stat` (1 second) and its setter does not apply to directories, so the `FileSystemWatcher`'s polling fallback does not observe sub-second changes there. The watcher's ctor now seeds the root's real mtime instead of the epoch (it avoids a pointless rescan at startup) and the interval became injectable so the contract can be tested. |
| 2026-10-16 | Gianfranco Ivan Enrique | Added the ninth concept (Pattern R17, the multi-process web engine relaunches your binary): `CefExecuteProcess` at the start of `main` in the editor and the exported game, with init after GL, pumping per frame and shutdown before tearing down ImGui/GL. |
| 2026-10-20 | Gianfranco Ivan Enrique | Added the tenth concept (Pattern R18, a file generated at configure time is valid for one configuration and no other) with its instance #1, following the configure failure of the Windows build with Visual Studio: the header with the test plugins' paths was generated into a shared file and CMake aborted when writing it once per configuration. |
| 2026-10-20 | Gianfranco Ivan Enrique | Added the eleventh concept (Pattern R19, a type declared with a class-key different from its definition produces two different symbols) with its instances #1–#2, following the LNK2019 when linking the engine with Visual Studio: `Mesh` and `Image` were forward-declared as `class` and are defined as `struct`, and MSVC distinguishes the two symbol names. |
| 2026-10-20 | Gianfranco Ivan Enrique | Added the twelfth concept (Pattern R20, the name of a persisted type depends on the compiler) with its instances #1–#5, following the failure of `prefab-tests` on Windows: MSVC writes `"class Transform"` in `typeid().name()` and the manual trimming of GCC's mangling truncated names containing `E`. |
| 2026-10-20 | Gianfranco Ivan Enrique | Added the thirteenth concept (Pattern R21, a third-party library built without RTTI invalidates `dynamic_cast`) with its instances #1–#2, following the abort of `tilemap-tests` on Windows: vcpkg's Bullet package is built with `USE_MSVC_DISABLE_RTTI=ON` and the `dynamic_cast` on a shape read a null typeinfo. |
| 2026-10-20 | Gianfranco Ivan Enrique | Added the fourteenth concept (Pattern R22, a length read from the binary used as an allocation size) with its instances #1–#3: the lengths of the script path, the clip name and the value tree were bounded and checked against the remaining content; without a bound, a corrupt file aborted the engine with `std::length_error`. |
| 2026-10-20 | Gianfranco Ivan Enrique | Added the fifteenth concept (Pattern R23, the tag of a saved value stops matching its field) with its instance #1: a script that changes a field's type left the inspector's `std::variant` with the old alternative and the ImGui render aborted with `std::bad_variant_access`. |
| 2026-10-20 | Gianfranco Ivan Enrique | Added the sixteenth concept (Pattern R24, a `continue` skips the iterator's advance and the loop never ends) with its instance #1: the editor's preview pass spun on the same element if the backend was not available. |
| 2026-10-20 | Gianfranco Ivan Enrique | Added the seventeenth concept (Pattern R25, an availability check weaker than the initialization behind it) with its instance #1: the OpenGL backend's `available()` checked only one of the thirty functions the load requires. |
| 2026-10-21 | Gianfranco Ivan Enrique | Added the eighteenth concept (Pattern R26, the frame starts clean) with its instance #1: the exported game did not clear the framebuffer, the depth buffer did not start at 1.0 on the machine's driver and the window stayed black. |
| 2026-10-21 | Gianfranco Ivan Enrique | Added the nineteenth concept (Pattern R27, what only another tool compiles, nobody compiles) with its instances #1–#2: the exported game's entry point was left out of every build (only the exporter compiled it) and the generated project inherited the engine's sanitizers, which the export toolchain does not ship. |
| 2026-10-21 | Gianfranco Ivan Enrique | Added the twentieth concept (Pattern R28, the result of an operation is kept and shown) with its instance #1: the export dialog drew the reason only while the export was running, and with the editor started with `--proyecto` the dialog received an empty project: the export was rejected and the failure was lost. |
| 2026-10-21 | Gianfranco Ivan Enrique | Added the twenty-first concept (Pattern R29, a library's dependencies are dependencies of whoever uses it) with its instance #1: the exported game only shipped the DLLs it imported itself, and the ones those import (zlib and minizip, from the model library) were left out: at startup, the system asked for them. |
| 2026-10-21 | Gianfranco Ivan Enrique | Added the twenty-second concept (Pattern R30, two operations that compile need their own working directory) with its instance #1: the export compiled in `<salida>_build`, a fixed name that was emptied when starting; two simultaneous exports stepped on each other and the first one failed with "dependency file" errors unrelated to the code. |
| 2026-10-21 | Gianfranco Ivan Enrique | Added the second instance of Pattern R28 (the result of an operation is kept and shown): the export's build output was only printed to the editor's terminal, so it could not be reviewed; it now stays in its own trace file, whose path the final message announces. |
| 2026-10-21 | Gianfranco Ivan Enrique | Added the twenty-third and twenty-fourth concepts (Pattern R31, the system's file clipboard is not text; Pattern R32, the system's drop arrives outside the GUI frame) with one instance #1 each: the file clipboard is published as a `CF_HDROP` block on Windows and as a `text/uri-list` on Linux, and the drop is delivered by the windowing library in its event loop, when the view does not yet know which folder it is showing. |
| 2026-10-21 | Gianfranco Ivan Enrique | Added instances #5–#6 of Pattern R7 (explicit cache invalidation): the "Copy Exist File" menu copied the file without invalidating the grid cache, and importing from the system did not do it either. |

---

*This document is alive: every new bug of this class must be recorded in its concept's table (§2 for the first, §6.5 for the second, §7.5 for the third, §8.5 for the fourth, §9.5 for the fifth, §10.5 for the sixth, §11.5 for the seventh, §12.6 for the eighth, §13.6 for the ninth, §14.6 for the tenth, §15.6 for the eleventh, §16.6 for the twelfth, §17.6 for the thirteenth, §18.6 for the fourteenth, §19.6 for the fifteenth, §20.6 for the sixteenth, §21.6 for the seventeenth, §22.6 for the eighteenth, §23.6 for the nineteenth, §24.6 for the twentieth, §25.6 for the twenty-first, §26.6 for the twenty-second, §27.6 for the twenty-third and §28.6 for the twenty-fourth); if it reveals a new pattern, it must be added to §4.*

## CEF: "Invalid file descriptor to ICU data received" in InitializeICU

- **Symptom**: when starting the engine with `FUNSHI_CEF=ON`, `CefInitialize` aborts in
  `base::i18n::InitializeICU()` with `Invalid file descriptor to ICU data received`
  (SIGTRAP). Build and tests pass; only the real startup fails.
- **Evidence**: the `gdb` backtrace shows the failure in `CefInitialize` →
  `content::ContentMainRunnerImpl::Initialize` → `base::i18n::InitializeICU`.
  `icudtl.dat` is next to the binary and is valid (magic `90 00 da 27`).
- **Probable cause**: a difference between the working probe (`sondas/cef_probe/`) and
  the engine in how CEF starts (argv[0]/cwd, auxiliary files such as
  `v8_context_snapshot.bin`, `chrome_*.pak`, or the `CefSettings` configuration).
  The probe does start; the engine does not, despite having the same resources.
- **Real cause (solved 2026-10-17)**: CEF looks for `icudtl.dat` (and the rest of the
  resources) **in the directory of `libcef.so`**, not next to the executable. In the
  build, `libcef.so` lives in `build-cef/cef/.../Release/` while the
  resources were copied to `build-cef/` (next to the binary). That is why
  `InitializeICU` received an invalid fd.
- **Fix**: copy `icudtl.dat` (and `v8_context_snapshot.bin`, `resources.pak`,
  `chrome_*.pak`, `locales/`) to the directory of `libcef.so`. After that the
  engine started with `[webui] Backend activo: cef`.
- **Status**: solved for the development build; CMake's POST_BUILD must
  copy the resources next to `libcef.so` (not only next to the executable) so that
  export and CI work. The `resources.pak` warning (not found in the
  cwd) is minor and is solved by copying that file too.
- **Checklist**: check that all of the probe's files are copied
  (`v8_context_snapshot.bin`, `chrome_100/200_percent.pak`, `resources.pak`,
  `icudtl.dat`, `locales/`, `libcef.so`), that `CefExecuteProcess` is called
  first in `main`, and that `argv[0]` points to the real binary.
