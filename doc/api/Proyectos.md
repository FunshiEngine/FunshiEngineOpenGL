# Referencia de API — Proyectos

**Español** · [English](Proyectos.en.md) · [Português](Proyectos.pt.md) · [Русский](Proyectos.ru.md) · [Deutsch](Proyectos.de.md) · [日本語](Proyectos.ja.md)

Ciclo de vida del proyecto activo en el editor: entrar a un proyecto, crearlo, renombrarlo, importarlo o eliminarlo según los pedidos del menú de inicio, guardar su escena y configuración, y administrar las varias escenas del proyecto a través de su índice. Incluye el manejo del layout de ImGui por proyecto (`LayoutInterfazProyecto`) y la vigilancia de cambios externos en los archivos de `Memory/` (`VigilanteArchivosMemory`).

Cada archivo de `FunshiEngineGL/src/` aparece con sus clases, structs, uniones y enums; debajo de cada tipo, una tabla con todas sus funciones miembro. Las funciones que no pertenecen a un tipo (libres, de un namespace o internas del archivo) se listan al final de cada archivo.

## [`Proyectos/GestorDeProyectos.h`](../../FunshiEngineGL/src/Proyectos/GestorDeProyectos.h)

### `class GestorDeProyectos`

Orquesta el proyecto activo del editor: lo prepara al arrancar, entra a otro proyecto restaurando configuración, ventanas y escena, ejecuta los pedidos del `MenuGUI` (abrir, crear, renombrar, eliminar, desvincular, importar), guarda proyecto y escena y reescribe rutas al mover archivos. También administra el índice de escenas del proyecto (abrir, crear, duplicar, renombrar, borrar, marcar inicial) y aplica cambios externos detectados por `VigilanteArchivosMemory`; recibe por inyección `EditorConfig`, `GameScene`, `GUIManager` y `MenuGUI`.

| Función | Descripción |
|---|---|
| `GestorDeProyectos(EditorConfig & config,GameScene * escena,GUIManager * gui,MenuGUI * menu)` | Guarda las referencias no propietarias a la configuración, la escena, el gestor de GUI y la fachada del menú, sin proyecto activo. |
| `const std::string & proyectoActual() const` | Devuelve el nombre del proyecto activo, vacío si no hay. |
| `void fijarProyectoActual(const std::string & nombre)` | Asigna el nombre del proyecto activo sin cargar nada. |
| `bool hayProyecto() const` | Devuelve `true` si hay un proyecto activo. |
| `void fijarAlCambiarProyecto(std::function<void ()> cb)` | Registra la función que se invoca cada vez que se carga o cambia el proyecto activo. |
| `void fijarImguiIO(ImGuiIO * io)` | Pasa al gestor de layout el `ImGuiIO`, creado después del gestor durante el arranque. |
| `void aplicarImguiIniDelProyectoActual()` | Hace que ImGui use el archivo de layout del proyecto activo, o ninguno si no hay proyecto. |
| `void prepararProyectoAlArrancar()` | Si hay proyecto activo, asegura su estructura de carpetas, registra el acceso, dirige el log de diagnósticos al proyecto, recarga su configuración e índice de escenas, configura GUI y escena, actualiza la barra de menú, enfoca la vista de escena y notifica el cambio de proyecto. |
| `void guardarProyectoCompleto(bool forzarGuardarEscena=true)` | Guarda la escena abierta (siempre si `forzarGuardarEscena`, o solo si tiene cambios), recoge en la configuración los valores actuales de menú, ventanas, gizmo y cámaras, guarda la configuración general y la del proyecto y muestra un mensaje en la barra de estado. Sin proyecto activo solo informa que no hay nada que guardar. |
| `void sincronizarProyectoDesdeMenu()` | Ejecuta el pedido de proyecto del menú cuando el nombre elegido difiere del activo: renombra la carpeta o conmuta si hay renombre en espera, o abre o crea el proyecto según exista su carpeta, guardando antes el estado del activo y persistiendo la dimensión de un proyecto nuevo. Rechaza crear sobre una carpeta existente o abrir una inexistente y siempre consume la intención y la ubicación del menú. |
| `void eliminarProyectoDesdeMenu()` | Atiende los pedidos de eliminar (borra la carpeta) o desvincular (lo quita del registro) un proyecto, actualiza perfiles de atajos y lista; si era el activo, vuelve al estado sin proyecto y limpia la raíz de assets y el layout. |
| `void importarProyectoDesdeMenu()` | Si hay pedido de importación, vuelve a analizar el origen y lo copia a la ubicación pedida o lo vincula en su lugar, deja el resultado en el menú y, en caso de éxito, guarda el estado del activo y entra al proyecto importado. |
| `void reflejarProyectoEnMenuBar() const` | Informa a la barra de menú el proyecto activo y si es 2D, para el diálogo de exportación; no hace nada sin proyecto. |
| `void manejarArchivosReubicados(const std::string & rutaAnterior,const std::string & rutaNueva)` | Reescribe en la escena las rutas de recursos que estaban bajo `rutaAnterior` para que apunten bajo `rutaNueva` y, si hubo cambios, guarda la escena de inmediato. |
| `const IndiceEscenas::Indice & indiceEscenas() const` | Devuelve el índice de escenas del proyecto activo. |
| `const IndiceEscenas::Entrada & escenaActual() const` | Devuelve la entrada del índice de la escena abierta, o la escena inicial si el identificador actual no está en el índice. |
| `std::string prefijoEscenaActual() const` | Devuelve el prefijo de ruta de los archivos de la escena abierta dentro del proyecto. |
| `std::string rutaBBDDEscenaActual() const` | Devuelve la ruta del índice de objetos (`BBDDObjetos.txt`) de la escena abierta. |
| `std::string rutaDirEscenaActual() const` | Devuelve la carpeta con los archivos de objetos de la escena abierta. |
| `bool abrirEscena(const std::string & id,bool guardarAntes)` | Abre otra escena del proyecto: opcionalmente guarda la actual, conserva su cámara activa y de edición, restaura las de la escena destino, la carga y guarda la configuración. Devuelve `false` sin proyecto, si el id no existe o si el juego está en marcha, y `true` si ya era la abierta. |
| `bool crearEscena(const std::string & nombre,bool guardarAntes,std::string & error)` | Agrega una escena al índice, crea su carpeta, escribe el índice, la abre y la guarda en disco. Devuelve `false` con el motivo en `error` sin proyecto, con el juego en marcha o si falla la validación, la carpeta o la escritura. |
| `bool duplicarEscena(const std::string & id,const std::string & nombre,std::string & error)` | Crea una escena nueva copiando en disco los archivos de la escena `id` (guardándola antes si es la abierta) y la agrega al índice. Devuelve `false` con el motivo en `error` si la escena no existe o falla la copia o la escritura del índice, borrando la copia parcial. |
| `bool renombrarEscena(const std::string & id,const std::string & nombre,std::string & error)` | Cambia el nombre visible de la escena en el índice y lo escribe a disco. Devuelve `false` con el motivo en `error` si falla la validación o la escritura, sin cambiar el índice en memoria. |
| `bool borrarEscena(const std::string & id,std::string & error)` | Quita la escena del índice, lo escribe y luego borra sus archivos y su estado guardado. Devuelve `false` con el motivo en `error` si no existe, es la escena abierta o falla la escritura del índice. |
| `bool marcarEscenaInicial(const std::string & id,std::string & error)` | Marca la escena como la que inicia el juego y escribe el índice. Devuelve `false` con el motivo en `error` si falla la validación o la escritura. |
| `void fijarAlCambiarEscena(std::function<void ()> cb)` | Registra la función que se invoca cuando cambia la escena abierta o el índice de escenas. |
| `void revisarArchivosExternosProyecto(float dt)` | Actualiza el vigilante de `Memory/` y registra los cambios externos de configuración o índice; fuera del modo juego aplica la configuración externa y relee el índice, abriendo la escena inicial si la abierta desapareció. |
| `void revisarIndiceEscenasExterno()` | Llama a `revisarArchivosExternosProyecto` con un paso de 0.016 s. |
| `void notificarConfigProyectoGuardada()` | Marca la configuración del proyecto como sincronizada con disco tras un guardado propio, para que no se tome como cambio externo. |
| `CatalogoEscenasJuego::Catalogo catalogoJuego()` | Refresca índice y configuración si cambiaron en disco y devuelve el catálogo de escenas para el juego en marcha, con la cámara activa de cada escena; vacío si no hay proyecto. |
| `void fijarArrancarEnEscenaInicial(bool inicial)` | Indica si al cargar el índice se abre la escena inicial en lugar de la última abierta en el editor. |
| `void configurarVigilanteMemory()` | Borra los cambios externos en espera y configura el vigilante sobre la carpeta `Memory/`, la configuración y el índice del proyecto activo, o lo limpia si no hay proyecto. |
| `void recordarSelloIndice()` | Marca el índice de escenas como sincronizado con disco. |
| `void recordarSelloConfig()` | Marca la configuración del proyecto como sincronizada con disco. |
| `bool refrescarIndiceDesdeDiscoSiCambio()` | Si el índice cambió en disco, lo relee y lo marca sincronizado. Devuelve `true` si lo reemplazó y `false` si no hay proyecto, no cambió o no se pudo leer. |
| `void aplicarConfigExternaEnEditor()` | Recarga la configuración del proyecto modificada fuera del editor y, si cambió, aplica a la escena y a la GUI ventanas, gizmo, cámara activa y cámara de edición. |
| `void cargarIndiceEscenas()` | Lee el índice de escenas del proyecto (o usa el índice por defecto si está dañado), configura el vigilante y elige la escena a abrir: la inicial si se pidió, o la última abierta si sigue existiendo; ajusta las cámaras guardadas de esa escena. |
| `bool escribirIndiceEscenas(std::string & error)` | Escribe el índice de escenas a disco y lo marca sincronizado. Devuelve `false` con el motivo en `error` si falla. |
| `void cargarEscenaActual()` | Limpia el historial de deshacer, fija la dimensión, carga la escena abierta y le aplica la cámara activa y la de edición guardadas. |
| `void guardarEstadoActivo()` | Si hay proyecto activo, guarda en su configuración el estado de ventanas, gizmo y cámaras y la escribe a disco. |
| `void entrar(const std::string & destino)` | Cambia el proyecto activo a `destino`: registra el acceso, fija la raíz de assets, limpia registros y cachés globales, conmuta el layout, carga configuración e índice, restaura ventanas, carga la escena con la dimensión correcta, aplica gizmo y cámaras y notifica los cambios de proyecto y escena. |
| `void procesarCargaIniDiferida()` | Ejecuta la carga en espera del layout del proyecto; debe llamarse después de `ImGui::NewFrame()`. |
| `void enfocarVistaEscenaAlEntrar()` | Activa el espacio de trabajo Escena, cierra el editor de texto y pide enfocar la pestaña Vista de escena cuando el layout esté cargado. |
| `void aplicarFocoVistaEscenaSiPendiente()` | Enfoca la pestaña Vista de escena si había un pedido en espera y el layout ya cargó. |

## [`Proyectos/GestorDeProyectosEscenas.cpp`](../../FunshiEngineGL/src/Proyectos/GestorDeProyectosEscenas.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::string bbddDe(const std::string & prefijo)` | Devuelve la ruta del índice de objetos de una escena: el prefijo seguido de `BBDDObjetos.txt`. |
| `std::string manifiestoDe(const std::string & prefijo)` | Devuelve la ruta del manifiesto de assets de una escena: el prefijo seguido de `SceneAssets.json`. |
| `std::string carpetaDe(const std::string & prefijo)` | Devuelve la carpeta de objetos de una escena: el prefijo seguido de `/`. |

## [`Proyectos/LayoutInterfazProyecto.h`](../../FunshiEngineGL/src/Proyectos/LayoutInterfazProyecto.h)

### `class LayoutInterfazProyecto`

Administra el archivo de layout de ImGui (`imgui.ini`) del proyecto activo, guardado en su carpeta `Memory/`: decide qué archivo usa ImGui, vuelca el layout del proyecto saliente y carga el del entrante en el cuadro siguiente, cuando sus ventanas ya existen.

| Función | Descripción |
|---|---|
| `void fijarImguiIO(ImGuiIO * io)` | Asigna el `ImGuiIO` sobre el que se configura el archivo de layout. |
| `void aplicarProyecto(const std::string & nombreProyecto)` | Fija como archivo de layout de ImGui el `imgui.ini` del proyecto indicado, o ninguno si el nombre está vacío. |
| `void conmutarProyecto(const std::string & nombreProyecto)` | Vuelca el layout vigente, aplica el del proyecto indicado y deja programados su carga diferida y el foco en la vista de escena. |
| `void volcarLayoutVigente()` | Escribe a disco el layout actual en el archivo activo de ImGui, si hay uno. |
| `void procesarCargaDiferida()` | Si hay una carga en espera, lee el layout desde disco con `ImGui::LoadIniSettingsFromDisk` y marca los nodos de dock como vivos en el cuadro actual para que conserven su acoplamiento. |
| `void pedirFocoVistaEscena()` | Registra un pedido de enfocar la pestaña Vista de escena. |
| `void aplicarFocoVistaEscenaSiPendiente()` | Si hay pedido de foco y no queda carga en espera, selecciona la pestaña Vista de escena en su dock y le da el foco; espera si la ventana aún no existe. |

## [`Proyectos/VigilanteArchivosMemory.h`](../../FunshiEngineGL/src/Proyectos/VigilanteArchivosMemory.h)

### `class VigilanteArchivosMemory`

Detecta cambios externos en `ConfiguracionProyecto.json` y `Escenas.json` dentro de `Memory/` comparando sellos (existencia, fecha y tamaño). Usa `FileSystemWatcher` para saber cuándo consultar el disco, con un sondeo de respaldo y un tiempo de estabilización antes de informar un cambio; no es copiable.

| Función | Descripción |
|---|---|
| `VigilanteArchivosMemory()` | Constructor por defecto: vigilante sin configurar. |
| `~VigilanteArchivosMemory()` | Destructor por defecto: libera el `FileSystemWatcher` propio. |
| `VigilanteArchivosMemory(const VigilanteArchivosMemory &) = delete` | Constructor de copia eliminado: `VigilanteArchivosMemory` no se puede copiar. |
| `VigilanteArchivosMemory & operator =(const VigilanteArchivosMemory &) = delete` | Operador de asignación por copia eliminado: `VigilanteArchivosMemory` no se puede copiar. |
| `void configurar(const std::string & directorioMemory,const std::string & rutaConfig,const std::string & rutaIndice,float debounceSegundos=0.15f)` | Configura las rutas de configuración e índice y el tiempo de estabilización, crea un `FileSystemWatcher` sobre la carpeta `Memory/` si existe y toma los sellos actuales como sincronizados. |
| `void limpiar()` | Libera el watcher y vuelve al estado sin configurar. |
| `void marcarConfigSincronizada()` | Consume las notificaciones del watcher y toma el sello actual de la configuración como sincronizado, descartando la estabilización en curso. |
| `void marcarIndiceSincronizado()` | Consume las notificaciones del watcher y toma el sello actual del índice como sincronizado, descartando la estabilización en curso. |
| `void actualizar(float dt,bool & outCambioConfig,bool & outCambioIndice)` | Avanza `dt` y decide si consultar sellos: cuando el watcher notificó actividad o vence el sondeo de respaldo (2.5 s con vigilancia nativa, 0.5 s sin ella). Escribe en las salidas si la configuración o el índice cambiaron de forma estable. |
| `bool configCambioEnDisco() const` | Calcula el sello actual de la configuración y devuelve `true` si difiere del sincronizado. |
| `bool indiceCambioEnDisco() const` | Calcula el sello actual del índice y devuelve `true` si difiere del sincronizado. |
| `static SelloArchivo calcularSello(const std::string & ruta)` | Devuelve el sello del archivo regular de `ruta` (existencia, fecha en nanosegundos y tamaño); si la ruta está vacía o no es un archivo regular devuelve un sello de inexistente. |
| `bool evaluarArchivo(EstadoArchivo & estado,float dt,bool revisarSello)` | Si `revisarSello`, compara el sello actual con el sincronizado y arranca o reinicia la estabilización; cuando el sello permanece igual durante el tiempo de estabilización devuelve `true` si difiere del sincronizado, y `false` en cualquier otro caso. |

### `struct VigilanteArchivosMemory::SelloArchivo`

Huella de un archivo para detectar cambios: si existe, fecha de modificación en nanosegundos y tamaño en bytes.

| Función | Descripción |
|---|---|
| `bool operator ==(const SelloArchivo & otro) const` | Devuelve `true` si existencia, fecha y tamaño coinciden. |
| `bool operator !=(const SelloArchivo & otro) const` | Devuelve `true` si difiere alguno de los tres campos. |

### `struct VigilanteArchivosMemory::EstadoArchivo`

Estado de vigilancia de un archivo: ruta, último sello sincronizado, último sello observado y acumulador del tiempo de estabilización en espera.
