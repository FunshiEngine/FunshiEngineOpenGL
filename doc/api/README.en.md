# API Reference — FunshiEngineGL

[Español](README.md) · **English** · [Português](README.pt.md) · [Русский](README.ru.md) · [Deutsch](README.de.md) · [日本語](README.ja.md)

Complete reference of the classes, structs, unions, enums and functions in the `FunshiEngineGL/src/` source code, organized by module (top-level folder). Third-party libraries (`ImGui`, `miniaudio`, `ImGuizmo` and `External/`) are not part of this reference. The architecture and the interactions between modules are described in [doc/uml](../uml/ArquitecturaUML.en.md).

| Module | Types | Functions | Contents |
|---|---:|---:|---|
| [Animacion](Animacion.en.md) | 33 | 87 | The engine's animation logic without OpenGL or ImGui dependencies: `Transform` keyframe clips with JSON loading and saving, data and CPU evaluation of skeletons with skinning, and animation state graphs with their runtime state machine. |
| [Assets](Assets.en.md) | 21 | 127 | Loads, caches and describes the project's resources on the CPU, without depending on OpenGL: meshes (`Mesh`, `AssetManager`, `AssimpMeshLoader`), images (`Image`, `TextureManager`, `StbImageLoader`), tilesets, geometric primitives and the editable sprite canvas. |
| [Audio](Audio.en.md) | 13 | 144 | The engine's audio subsystem. |
| [Behaviour](Behaviour.en.md) | 75 | 1144 | The engine's scripting system: defines the `IScriptBehaviour` interface and the C function tables (`ApiScriptGameObject` and `ScriptServices`) that C++, Rust, Java and Kotlin scripts use to operate on objects and services without linking against the engine. |
| [Comandos](Comandos.en.md) | 19 | 112 | The editor's undo and redo system based on the Command pattern. |
| [Configuracion](Configuracion.en.md) | 39 | 296 | The editor's persistent configuration and on-disk project management. |
| [Control](Control.en.md) | 7 | 52 | The editor's local control channel for external tools such as the CLI. |
| [ControlVersiones](ControlVersiones.en.md) | 7 | 45 | Integration of the editor with the project's version control through the system `git` and GitHub's `gh` CLI. |
| [Diagnosticos](Diagnosticos.en.md) | 5 | 42 | Structured diagnostics registry of the engine. |
| [Entity](Entity.en.md) | 4 | 50 | Common base of scene objects. |
| [Estructuras](Estructuras.en.md) | 17 | 180 | Generic template-based data structures: doubly linked lists with sentinels and with priority, linked general and binary trees, vector-based heaps and merge sort. |
| [Events](Events.en.md) | 10 | 18 | The engine's publish/subscribe event buses. |
| [ExcepcionesCPP](ExcepcionesCPP.en.md) | 6 | 14 | The engine's exception hierarchy based on `std::runtime_error`. |
| [Exportador](Exportador.en.md) | 16 | 120 | Export of editor projects as standalone games for Linux, Windows (native or cross-compiled with MinGW) and Android. |
| [FileManager](FileManager.en.md) | 8 | 90 | Facade of the editor's file browser and associated system services. |
| [Fisicas](Fisicas.en.md) | 16 | 84 | The engine's physics simulation subsystem on top of Bullet. |
| [GestorDeArchivos](GestorDeArchivos.en.md) | 4 | 45 | File system access for the editor's file browser: builds with `std::filesystem` a linked tree of a project's folders and files and offers create, delete, copy, rename and move operations. |
| [GUI](GUI.en.md) | 149 | 1116 | Base of the editor's ImGui windows and centralized registry of their names. |
| [GUIManager](GUIManager.en.md) | 2 | 43 | Central composition of the editor interface. |
| [Herramientas](Herramientas.en.md) | 8 | 59 | Cross-cutting engine utilities: loading and caching of interface icons, resolution of resource folders relative to the executable, validation of lengths read from binaries, platform-dependent path comparison, portable RTTI type names, material presets and the generic tree traversal for drawing hierarchies with ImGui. |
| [Hilos](Hilos.en.md) | 6 | 47 | The engine's concurrency infrastructure. |
| [Iluminacion](Iluminacion.en.md) | 4 | 28 | CPU lighting computation. |
| [Input](Input.en.md) | 14 | 127 | Engine input: the editor's input manager on top of GLFW (shortcuts, camera navigation and orbit, cursor capture) and the GLFW-independent input module for scripts, which records keyboard, mouse, gamepad and touch controls. |
| [Inspeccion](Inspeccion.en.md) | 9 | 78 | Headless scene inspection and editing API, used by the CLI and by windowless tests. |
| [Localizacion](Localizacion.en.md) | 2 | 17 | The engine's multilingual text system. |
| [Matematicas](Matematicas.en.md) | 2 | 14 | The engine's basic math types. |
| [Mods](Mods.en.md) | 26 | 82 | The editor's native mod system. |
| [Navegacion](Navegacion.en.md) | 3 | 20 | Agent navigation over a 2.5D grid. |
| [Objetos](Objetos.en.md) | 110 | 1059 | The engine's scene objects: `GameObject` and its variants, its runtime identifier, unique names and the tag registry. |
| [Particulas](Particulas.en.md) | 8 | 44 | CPU particle system, without OpenGL dependencies: emission parameters, per-particle state, simulation with a bounded budget and generation of quad geometry for the renderer. |
| [Principal](Principal.en.md) | 6 | 35 | Files at the root of the source code: the executable's entry point and the startup, interface configuration, main loop and shutdown phases of the editor, together with the GLFW window with its OpenGL context and the global frame clock. |
| [Proyectos](Proyectos.en.md) | 5 | 69 | Lifecycle of the active project in the editor: entering a project, creating, renaming, importing or deleting it according to the start menu's requests, saving its scene and configuration, and managing the project's multiple scenes through its index. |
| [Red](Red.en.md) | 27 | 148 | The engine's multiplayer subsystem over UDP. |
| [Rendering](Rendering.en.md) | 170 | 865 | The engine's graphics abstraction layer. |
| [Runtime](Runtime.en.md) | 3 | 32 | Entry points and execution core of the exported game, without editor code. |
| [Scenes](Scenes.en.md) | 68 | 673 | The engine's game and editing scene. |
| [States](States.en.md) | 4 | 22 | Global application state and transition rules between the start menu, the editor and the simulation. |
| [Terminal](Terminal.en.md) | 9 | 77 | The editor's integrated terminal. |
| [Toolchains](Toolchains.en.md) | 12 | 86 | Management of the external tools the engine uses to export, compile scripts and test on Android. |
| [UI](UI.en.md) | 19 | 71 | Native game interface (HUD) in pure logic, without graphics dependencies: widget types, canvas with anchor-based layout, layout and editing of Canvas elements, and an interaction system with multiple pointers. |
| [WebUI](WebUI.en.md) | 16 | 138 | Subsystem of HTML interfaces embedded in the game. |

Total: 982 types and 7600 functions.

## How to read the reference

- Each module has its own document; inside it, one section per file with a link to the source code.
- Each function signature is its declaration: return type, name and parameters, with `static`, `virtual`, `explicit`, `inline`, `override`, `= 0`, `= delete` or `= default` where applicable.
- Nested types appear with their qualified name (`Outer::Inner`). Types and functions in an anonymous namespace are shown as `(anonymous)::name` and are only visible inside their file.
