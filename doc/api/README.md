# Referencia de API — FunshiEngineGL

**Español** · [English](README.en.md) · [Português](README.pt.md) · [Русский](README.ru.md) · [Deutsch](README.de.md) · [日本語](README.ja.md)

Referencia completa de las clases, structs, uniones, enums y funciones del código fuente de `FunshiEngineGL/src/`, ordenada por módulo (carpeta de primer nivel). Las bibliotecas de terceros (`ImGui`, `miniaudio`, `ImGuizmo` y `External/`) no forman parte de esta referencia. La arquitectura y las interacciones entre módulos se describen en [doc/uml](../uml/ArquitecturaUML.md).

| Módulo | Tipos | Funciones | Contenido |
|---|---:|---:|---|
| [Animacion](Animacion.md) | 33 | 87 | Lógica de animación del motor sin dependencias de OpenGL ni ImGui: clips de keyframes de `Transform` con carga y guardado en JSON, datos y evaluación en CPU de esqueletos con skinning, y grafos de estados de animación con su máquina de estados de ejecución. |
| [Assets](Assets.md) | 21 | 127 | Carga, cachea y describe los recursos del proyecto en CPU, sin depender de OpenGL: mallas (`Mesh`, `AssetManager`, `AssimpMeshLoader`), imágenes (`Image`, `TextureManager`, `StbImageLoader`), tilesets, primitivas geométricas y el lienzo editable de sprites. |
| [Audio](Audio.md) | 13 | 144 | Subsistema de audio del motor. |
| [Behaviour](Behaviour.md) | 75 | 1144 | Sistema de scripts del motor: define la interfaz `IScriptBehaviour` y las tablas de funciones C (`ApiScriptGameObject` y `ScriptServices`) que los scripts C++, Rust, Java y Kotlin usan para operar sobre objetos y servicios sin enlazar contra el motor. |
| [Comandos](Comandos.md) | 19 | 112 | Sistema de deshacer y rehacer del editor basado en el patrón Command. |
| [Configuracion](Configuracion.md) | 39 | 296 | Configuración persistente del editor y gestión de proyectos en disco. |
| [Control](Control.md) | 7 | 52 | Canal de control local del editor para herramientas externas como la CLI. |
| [ControlVersiones](ControlVersiones.md) | 7 | 45 | Integración del editor con el control de versiones del proyecto mediante el `git` del sistema y la CLI `gh` de GitHub. |
| [Diagnosticos](Diagnosticos.md) | 5 | 42 | Registro estructurado de diagnósticos del motor. |
| [Entity](Entity.md) | 4 | 50 | Base común de los objetos de escena. |
| [Estructuras](Estructuras.md) | 17 | 180 | Estructuras de datos genéricas basadas en plantillas: listas doblemente enlazadas con centinelas y con prioridad, árboles generales y binarios enlazados, montículos sobre vector y ordenamiento por mezcla. |
| [Events](Events.md) | 10 | 18 | Buses de eventos publicación/suscripción del motor. |
| [ExcepcionesCPP](ExcepcionesCPP.md) | 6 | 14 | Jerarquía de excepciones del motor basada en `std::runtime_error`. |
| [Exportador](Exportador.md) | 16 | 120 | Exportación de proyectos del editor como juegos independientes para Linux, Windows (nativo o cruzado con MinGW) y Android. |
| [FileManager](FileManager.md) | 8 | 90 | Fachada del explorador de archivos del editor y servicios de sistema asociados. |
| [Fisicas](Fisicas.md) | 16 | 84 | Subsistema de simulación física del motor sobre Bullet. |
| [GestorDeArchivos](GestorDeArchivos.md) | 4 | 45 | Acceso al sistema de archivos para el explorador del editor: construye con `std::filesystem` un árbol enlazado de carpetas y archivos de un proyecto y ofrece operaciones de crear, eliminar, copiar, renombrar y mover. |
| [GUI](GUI.md) | 149 | 1116 | Base de las ventanas ImGui del editor y registro centralizado de sus nombres. |
| [GUIManager](GUIManager.md) | 2 | 43 | Composición central de la interfaz del editor. |
| [Herramientas](Herramientas.md) | 8 | 59 | Utilidades transversales del motor: carga y caché de iconos de la interfaz, resolución de carpetas de recursos relativas al ejecutable, validación de longitudes leídas de binarios, comparación de rutas según la plataforma, nombres portables de tipos RTTI, presets de materiales y el recorrido genérico de árboles para dibujar jerarquías con ImGui. |
| [Hilos](Hilos.md) | 6 | 47 | Infraestructura de concurrencia del motor. |
| [Iluminacion](Iluminacion.md) | 4 | 28 | Cálculo de iluminación en CPU. |
| [Input](Input.md) | 14 | 127 | Entrada del motor: el gestor de entrada del editor sobre GLFW (atajos, navegación y órbita de la cámara, captura del cursor) y el módulo de entrada para scripts, independiente de GLFW, que registra teclado, mouse, gamepad y controles táctiles. |
| [Inspeccion](Inspeccion.md) | 9 | 78 | API de inspección y edición de escenas sin interfaz gráfica, usada por la CLI y por pruebas sin ventana. |
| [Localizacion](Localizacion.md) | 2 | 17 | Sistema de textos multilingües del motor. |
| [Matematicas](Matematicas.md) | 2 | 14 | Tipos matemáticos básicos del motor. |
| [Mods](Mods.md) | 26 | 82 | Sistema de mods nativos del editor. |
| [Navegacion](Navegacion.md) | 3 | 20 | Navegación de agentes sobre una rejilla 2.5D. |
| [Objetos](Objetos.md) | 110 | 1059 | Objetos de escena del motor: `GameObject` y sus variantes, su identificador de runtime, nombres únicos y registro de etiquetas. |
| [Particulas](Particulas.md) | 8 | 44 | Sistema de partículas en CPU, sin dependencias de OpenGL: parámetros de emisión, estado de cada partícula, simulación con presupuesto acotado y generación de la geometría de cuadriláteros para el renderer. |
| [Principal](Principal.md) | 6 | 35 | Archivos de la raíz del código fuente: el punto de entrada del ejecutable y las fases de arranque, configuración de la interfaz, bucle principal y cierre del editor, junto con la ventana GLFW con su contexto OpenGL y el reloj global de frames. |
| [Proyectos](Proyectos.md) | 5 | 69 | Ciclo de vida del proyecto activo en el editor: entrar a un proyecto, crearlo, renombrarlo, importarlo o eliminarlo según los pedidos del menú de inicio, guardar su escena y configuración, y administrar las varias escenas del proyecto a través de su índice. |
| [Red](Red.md) | 27 | 148 | Subsistema multijugador del motor sobre UDP. |
| [Rendering](Rendering.md) | 170 | 865 | Capa de abstracción gráfica del motor. |
| [Runtime](Runtime.md) | 3 | 32 | Puntos de entrada y núcleo de ejecución del juego exportado, sin código del editor. |
| [Scenes](Scenes.md) | 68 | 673 | Escena de juego y edición del motor. |
| [States](States.md) | 4 | 22 | Estado global de la aplicación y reglas de transición entre el menú de inicio, el editor y la simulación. |
| [Terminal](Terminal.md) | 9 | 77 | Terminal integrada del editor. |
| [Toolchains](Toolchains.md) | 12 | 86 | Gestión de las herramientas externas que usa el motor para exportar, compilar scripts y probar en Android. |
| [UI](UI.md) | 19 | 71 | Interfaz de juego nativa (HUD) en lógica pura, sin dependencias gráficas: tipos de widgets, lienzo con layout por anclas, layout y edición de elementos de Canvas, y sistema de interacción con varios punteros. |
| [WebUI](WebUI.md) | 16 | 138 | Subsistema de interfaces HTML embebidas en el juego. |

Total: 982 tipos y 7600 funciones.

## Cómo leer la referencia

- Cada módulo tiene un documento propio; dentro de él, una sección por archivo con enlace al código fuente.
- La firma de cada función es la de su declaración: tipo de retorno, nombre y parámetros, con `static`, `virtual`, `explicit`, `inline`, `override`, `= 0`, `= delete` o `= default` cuando corresponde.
- Los tipos anidados aparecen con su nombre calificado (`Externo::Interno`). Los tipos y funciones de un namespace anónimo se muestran como `(anónimo)::nombre` y solo son visibles dentro de su archivo.
