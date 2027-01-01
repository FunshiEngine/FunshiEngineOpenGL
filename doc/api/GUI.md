# Referencia de API — GUI

**Español** · [English](GUI.en.md) · [Português](GUI.pt.md) · [Русский](GUI.ru.md) · [Deutsch](GUI.de.md) · [日本語](GUI.ja.md)

Base de las ventanas ImGui del editor y registro centralizado de sus nombres. `GeneralUserInterface` define el ciclo abrir, dibujar contenido y cerrar que implementan los paneles, y `WindowNames` provee los identificadores internos y los títulos traducidos que comparten el dock y los paneles.

Cada archivo de `FunshiEngineGL/src/` aparece con sus clases, structs, uniones y enums; debajo de cada tipo, una tabla con todas sus funciones miembro. Las funciones que no pertenecen a un tipo (libres, de un namespace o internas del archivo) se listan al final de cada archivo.

## Archivos de la raíz de `GUI/`

### [`GUI/GeneralUserInterface.h`](../../FunshiEngineGL/src/GUI/GeneralUserInterface.h)

#### `class GeneralUserInterface`

Clase base abstracta de las ventanas ImGui del editor. Guarda el nombre interno, el estado de visibilidad y las banderas de la ventana; `initGUI()` y `endGUI()` abren y cierran la ventana, y cada panel derivado implementa `contentGUI()` y `printGUI()`.

| Función | Descripción |
|---|---|
| `GeneralUserInterface(string nameGUI,bool stateGUI,ImGuiWindowFlags flagGUI)` | Construye la ventana con su nombre interno, su estado de visibilidad inicial y sus banderas de ImGui. |
| `virtual ~GeneralUserInterface() = default` | Destructor virtual por defecto. |
| `void setNameGui(string nameGUI)` | Reemplaza el nombre interno de la ventana. |
| `void setStateGui(bool stateGUI)` | Cambia el estado de visibilidad (abierta o cerrada) de la ventana. |
| `const string & getNameGui() const` | Devuelve una referencia constante al nombre interno de la ventana. |
| `bool getStateGui() const` | Devuelve el estado de visibilidad de la ventana. |
| `ImGuiWindowFlags getFlagGui() const` | Devuelve las banderas de ImGui de la ventana. |
| `virtual void initGUI()` | Abre la ventana con `ImGui::Begin` usando el título traducido de `WindowNames::titulo`, el estado de visibilidad (que ImGui puede poner en `false` al cerrarla) y las banderas. |
| `virtual void contentGUI() = 0` | Método virtual puro: dibuja el contenido del panel dentro de la ventana abierta. |
| `virtual void printGUI() = 0` | Método virtual puro: dibuja la ventana completa del panel en el frame actual. |
| `virtual void endGUI()` | Cierra la ventana con `ImGui::End`. |

### [`GUI/RutasAbiertas.h`](../../FunshiEngineGL/src/GUI/RutasAbiertas.h)

#### `class RutasAbiertas::FormaCacheada`

Forma canónica de la ruta abierta en un espacio de trabajo: se calcula una vez y se reutiliza mientras la ruta sea la misma.

| Función | Descripción |
|---|---|
| `const std::filesystem::path & de(const std::string & ruta)` | Devuelve la forma canónica de `ruta`; la calcula solo la primera vez o cuando `ruta` es distinta de la anterior. |

#### `class RutasAbiertas::Consulta`

Compara una ruta con una o varias rutas abiertas con la misma regla que `coinciden`: la forma canónica de la ruta consultada se calcula como mucho una vez y la de cada ruta abierta sale de su `FormaCacheada`.

| Función | Descripción |
|---|---|
| `explicit Consulta(const std::string & ruta)` | Prepara la consulta de `ruta`, que tiene que seguir viva mientras se use la consulta. |
| `bool coincide(const std::string & abierta,FormaCacheada & formaAbierta)` | Devuelve `true` si la ruta consultada y `abierta` nombran el mismo archivo (iguales como texto o con la misma forma canónica); `false` si `abierta` está vacía. |

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::filesystem::path formaCanonica(const std::string & ruta)` | Devuelve la forma canónica de `ruta` con `weakly_canonical` (resuelve `.`, `..` y los enlaces simbólicos de la parte que existe), o una ruta vacía si falla. |
| `bool coinciden(const std::string & ruta,const std::string & abierta)` | Devuelve `true` si `ruta` y `abierta` nombran el mismo archivo: son iguales como texto o tienen la misma forma canónica, también a través de enlaces simbólicos. Una ruta abierta vacía no coincide con nada. |
| `bool coinciden(const std::string & ruta,const std::filesystem::path & formaRuta,const std::string & abierta,FormaCacheada & formaAbierta)` | Igual que la anterior, con la forma canónica de `ruta` ya calculada en `formaRuta` y la de `abierta` sacada de `formaAbierta`. |
| `void calcularFormas(const std::vector<std::string> & rutas,std::vector<std::filesystem::path> & formas)` | Reemplaza el contenido de `formas` por la forma canónica de cada ruta de `rutas`, en el mismo orden. |
| `std::size_t formasCalculadas() noexcept` | Devuelve cuántas formas canónicas se calcularon desde que arrancó el proceso. |

### [`GUI/WindowNames.h`](../../FunshiEngineGL/src/GUI/WindowNames.h)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::string titulo(const std::string & nombre)` | Devuelve el título para `ImGui::Begin` con el formato `<nombre traducido>###<nombre>`, de modo que el ID de ImGui depende solo del nombre interno; si la ventana no tiene título traducible devuelve el nombre tal cual. |
| `const char * nombreVisible(const std::string & nombre)` | Devuelve el nombre visible de la ventana en el idioma vigente, o `nullptr` si no tiene título traducible. |
| `std::string idImGui(const std::string & nombre)` | Devuelve el nombre con el que ImGui busca o ancla la ventana: `###<nombre>` si tiene título traducible, o el nombre tal cual. |
| `std::string parteId(const char * nombreImGui)` | Devuelve la parte de ID de un nombre de ventana de ImGui: lo que sigue a `###`, o el nombre entero si no contiene esa secuencia. |

### [`GUI/WindowNames.cpp`](../../FunshiEngineGL/src/GUI/WindowNames.cpp)

#### `struct WindowNames::(anónimo)::TituloVentana`

Par de la tabla interna de títulos: nombre interno de una ventana del editor y la clave `Localizacion::Texto` de su título traducible.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `const TituloVentana * buscar(const std::string & nombre)` | Busca linealmente el nombre en la tabla de títulos traducibles y devuelve su entrada, o `nullptr` si la ventana no tiene título traducible. |

## GUI/DockSpaceGUI

Ventana raíz de acoplamiento (DockSpace) del editor basada en ImGui. Construye el diseño inicial de paneles, mantiene las ventanas acopladas dentro del espacio y guarda y restaura las pestañas activas y el foco al cambiar de espacio de trabajo.

### [`GUI/DockSpaceGUI/DockSpaceInterface.h`](../../FunshiEngineGL/src/GUI/DockSpaceGUI/DockSpaceInterface.h)

#### `class DockSpaceInterface`

Interfaz ImGui que crea el DockSpace que cubre el viewport principal y distribuye en él los paneles del editor (árbol de objetos, escenas, archivos, ajustes, vista de escena, carpeta, terminal y lista de cámaras). Recuerda el último nodo válido de cada ventana para reacoplar las que quedan flotando y guarda las pestañas seleccionadas por nodo para restaurarlas.

| Función | Descripción |
|---|---|
| `DockSpaceInterface(bool stateGUI)` | Construye la interfaz con el nombre `WindowNames::EditorDockSpace`, el estado de visibilidad `stateGUI` y la bandera `ImGuiWindowFlags_NoDocking`. |
| `void initGUI() override` | Obtiene el ID del DockSpace y, si el nodo todavía no existe, crea el diseño inicial: divide el espacio en columna izquierda (partida en dos), columna derecha, franja inferior y nodo central, acopla cada panel en su nodo y registra esos nodos como último destino válido de cada ventana. |
| `void contentGUI() override` | Dibuja el DockSpace sobre el viewport principal con el nodo central transparente (`PassthruCentralNode`) y las banderas de nodo de `Widgets`, aplicando el estilo de pestañas del editor alrededor de la llamada. |
| `void endGUI() override` | Implementación vacía: el DockSpace no requiere cierre explícito. |
| `void printGUI() override` | Ejecuta en orden `initGUI`, `contentGUI` y `endGUI`. |
| `void repararVentanasFlotantes()` | Recorre los paneles conocidos y las ventanas de vista previa; las que siguen acopladas en una hoja del DockSpace actualizan su último nodo válido, y las que quedaron flotando se reacoplan en ese último nodo o, si dejó de existir, en el nodo central o la primera hoja. No mueve ventanas mientras se arrastran con el botón izquierdo del ratón. |
| `void capturarEstadoTabs()` | Guarda la pestaña seleccionada de cada hoja que pertenece al DockSpace y el ID de la ventana con foco de navegación, salvo que sea un popup o un modal. |
| `void solicitarRestaurarEstadoTabs()` | Programa la restauración de pestañas durante los dos cuadros siguientes si hay pestañas o foco guardados. |
| `void cancelarRestauracionTabs()` | Anula la restauración de pestañas programada. |
| `bool restauracionTabsPendiente() const` | Indica si quedan cuadros pendientes de restauración de pestañas. |
| `void aplicarRestauracionTabsSiPendiente()` | Si hay una restauración programada y no hay un modal visible, vuelve a seleccionar en cada nodo la pestaña guardada que siga presente, devuelve el foco a la ventana guardada si estuvo activa y descuenta un cuadro de restauración. |

## GUI/EditorTexto

Editor de texto y código integrado en el editor del motor. `DocumentoTexto` lee y guarda archivos de forma atómica y detecta cambios en disco, y `EditorTextoInterface` presenta una ventana con pestañas, resaltado de sintaxis por lenguaje, búsqueda y confirmación al cerrar documentos con cambios sin guardar.

### [`GUI/EditorTexto/DocumentoTexto.h`](../../FunshiEngineGL/src/GUI/EditorTexto/DocumentoTexto.h)

#### `class DocumentoTexto`

Documento de texto abierto en el editor del motor: guarda la ruta, el último contenido leído o guardado y la fecha de modificación del archivo. Decide qué extensiones se editan en el motor, a qué lenguaje corresponden, y guarda de forma atómica; cada pestaña de `EditorTextoInterface` contiene uno.

| Función | Descripción |
|---|---|
| `static bool esEditable(const std::string & ruta)` | Devuelve `true` si la extensión del archivo está en la lista de formatos que se abren en el editor del motor (texto, código C/C++, Java, Rust, Kotlin, web, GLSL, Lua, JSON, YAML, INI, `.fnep`, `.log`, entre otros). |
| `static Lenguaje lenguajeDe(const std::string & ruta)` | Devuelve el `Lenguaje` que corresponde a la extensión del archivo; las extensiones no reconocidas dan `Texto`. |
| `bool abrir(const std::string & ruta,std::string & error)` | Lee el archivo completo en binario y lo guarda como contenido guardado, junto con la ruta y su fecha de modificación. Devuelve `false` y deja la ruta en `error` si no se puede abrir. |
| `bool guardar(const std::string & texto,std::string & error)` | Escribe `texto` en un `.tmp` y lo renombra sobre el archivo; si tiene éxito actualiza el contenido guardado y la fecha. Devuelve `false` y deja la ruta en `error` si la escritura o el renombrado fallan. |
| `bool estaSucio(const std::string & textoActual) const` | Devuelve `true` si `textoActual` difiere del último contenido guardado. |
| `bool cambioEnDisco() const` | Devuelve `true` si la fecha de modificación del archivo en disco difiere de la registrada al abrir o guardar. |
| `const std::string & ruta() const` | Devuelve la ruta del documento. |
| `const std::string & textoGuardado() const` | Devuelve el último contenido leído o guardado. |
| `std::string nombre() const` | Devuelve el nombre de archivo del documento, sin la carpeta. |
| `static std::string extension(const std::string & ruta)` | Devuelve la extensión del archivo en minúsculas, con el punto. |
| `void recordarFecha()` | Registra la fecha de modificación actual del archivo en disco. |

#### `enum DocumentoTexto::Lenguaje`

Lenguaje asociado a un documento según su extensión: `Texto`, `Cpp` (también Java, JavaScript, Rust y Kotlin), `C`, `Glsl` o `Lua`.

### [`GUI/EditorTexto/EditorTextoInterface.h`](../../FunshiEngineGL/src/GUI/EditorTexto/EditorTextoInterface.h)

#### `class EditorTextoInterface`

Ventana del editor de texto del motor, derivada de `GeneralUserInterface`. Maneja varias pestañas de documentos con resaltado de sintaxis mediante `TextEditor`, guardado con Ctrl+S, búsqueda con Ctrl+F, detección de cambios externos en disco y confirmación al cerrar documentos con cambios sin guardar.

| Función | Descripción |
|---|---|
| `EditorTextoInterface()` | Constructor: registra la ventana con el nombre `WindowNames::EditorTexto`, cerrada inicialmente y sin tomar foco al aparecer. |
| `void abrir(const std::string & ruta)` | Abre el archivo en una pestaña nueva, o enfoca la existente si ya estaba abierto, y muestra la ventana al frente. Configura el resaltado según la extensión, tabulación de 4 y el contenido leído; si no puede abrirlo muestra un mensaje de error. |
| `void cerrarTodas()` | Cierra todas las pestañas sin guardar y restablece el estado interno de foco, mensajes y búsqueda. |
| `void solicitarFoco()` | Solicita que la ventana pase al frente en el próximo cuadro. |
| `bool focoSolicitado() const` | Devuelve `true` si se solicitó traer la ventana al frente. |
| `std::size_t cantidadAbiertos() const` | Devuelve la cantidad de pestañas abiertas. |
| `bool estaAbierto(const std::string & ruta) const` | Devuelve `true` si la ventana está visible y el archivo está abierto en alguna pestaña, comparando rutas normalizadas. |
| `bool esArchivoActivo(const std::string & ruta) const` | Devuelve `true` si la ventana está visible y el archivo es el de la pestaña activa. |
| `std::string rutaActiva() const` | Devuelve la ruta del documento de la pestaña activa, o una cadena vacía si la ventana está oculta o no hay pestaña activa. |
| `void contentGUI() override` | Dibuja el contenido de la ventana: revisa cambios en disco, barra de herramientas, pestañas reordenables con marca de cambios sin guardar, aviso de cambio externo con opciones para recargar o ignorar, área de código con fuente monoespaciada y menú contextual de copiar, cortar, pegar y seleccionar el texto completo, barra de estado y modal de cierre. Atiende Ctrl+S y Ctrl+F cuando la ventana tiene foco. |
| `void printGUI() override` | Dibuja la ventana con tamaño inicial de 760 × 520 píxeles escalados, la trae al frente si se solicitó y llama a `contentGUI` cuando está visible. |
| `void guardar(Pestana & pestana)` | Guarda el texto de la pestaña en disco; si tiene éxito limpia las marcas de cambios y de cambio externo y muestra un aviso de guardado, y si falla muestra un mensaje de error. |
| `void recargar(Pestana & pestana)` | Vuelve a leer el archivo de la pestaña y reemplaza el texto del editor, descartando los cambios sin guardar; siempre limpia la marca de cambio externo. |
| `void cerrar(std::size_t indice)` | Cierra la pestaña del índice indicado y ajusta el índice activo si queda fuera de rango. |
| `void revisarDisco()` | Como máximo una vez por segundo revisa si los archivos abiertos cambiaron en disco: recarga los que no tienen cambios sin guardar y marca con aviso los que sí. |
| `void aplicarPaletaTema(TextEditor & editor) const` | Aplica al editor la paleta oscura o clara según el brillo del color de texto del estilo actual de ImGui. |
| `void dibujarBarraHerramientas()` | Dibuja la barra de herramientas con los botones Guardar (resaltado si hay cambios), Recargar, Deshacer, Rehacer y Buscar, y a la derecha un indicador de cambios sin guardar o el último mensaje. |
| `void dibujarBarraBusqueda(Pestana & pestana)` | Dibuja la barra de búsqueda si está activa: campo de texto (Enter busca, Shift+Enter hacia atrás), botones Anterior y Siguiente, cantidad de coincidencias y botón o Escape para cerrarla. |
| `void dibujarBarraEstado(const Pestana & pestana)` | Dibuja la barra de estado inferior con la ruta corta (menú contextual para copiar la ruta completa) y, a la derecha, línea y columna del cursor, cantidad de líneas, codificación y lenguaje. |
| `void dibujarEstadoVacio()` | Dibuja una tarjeta centrada con el título del editor y el aviso de que no hay archivos abiertos. |
| `void dibujarModalCerrar()` | Si hay una pestaña con cambios pidiendo cerrarse, muestra un modal para guardar y cerrar, descartar los cambios y cerrar, o cancelar (también con Escape). |
| `void buscarEnPestana(Pestana & pestana,bool haciaAtras)` | Busca el texto del filtro en el documento sin distinguir mayúsculas ASCII, cuenta las coincidencias y selecciona la siguiente o la anterior respecto del cursor, con vuelta al principio o al final. |
| `~EditorTextoInterface() = default` | Destructor por defecto; libera las pestañas y sus editores. |

#### `struct EditorTextoInterface::Pestana`

Estado de una pestaña del editor: documento, ruta normalizada, control `TextEditor`, nombre del lenguaje, si tiene cambios sin guardar y si el archivo cambió en disco.

### [`GUI/EditorTexto/EditorTextoInterface.cpp`](../../FunshiEngineGL/src/GUI/EditorTexto/EditorTextoInterface.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::string extensionMinusculas(const std::string & ruta)` | Devuelve la extensión del archivo en minúsculas, con el punto. |
| `TextEditor::LanguageDefinition definicionJava()` | Devuelve una definición de lenguaje Java para el editor de código, basada en la de C++ con las palabras clave de Java y tipos conocidos como `String`, `List` o `Comportamiento`. |
| `TextEditor::LanguageDefinition definicionKotlin()` | Devuelve una definición de lenguaje Kotlin para el editor de código, basada en la de C++ con las palabras clave de Kotlin. |
| `TextEditor::LanguageDefinition definicionRust()` | Devuelve una definición de lenguaje Rust para el editor de código, basada en la de C++ con las palabras clave de Rust. |
| `TextEditor::LanguageDefinition definicionJson()` | Devuelve una definición de lenguaje JSON para el editor de código con expresiones regulares para cadenas, números, identificadores y puntuación, sin comentarios y con las palabras clave `true`, `false` y `null`. |
| `TextEditor::LanguageDefinition definicionParaRuta(const std::string & ruta,std::string & nombreSalida)` | Devuelve la definición de lenguaje para resaltar el archivo según su extensión (Java, Kotlin, Rust, JSON, C++, C, GLSL, Lua o JavaScript) y escribe su nombre visible en `nombreSalida`; para otras extensiones devuelve una definición plana con nombre `HTML`, `CSS`, `Markdown` o `Texto`. |
| `TextEditor::Palette construirPaletaModerna(bool oscuro)` | Construye la paleta de colores del editor de código en variante oscura o clara; el cursor y la selección toman el color de acento activo de ImGui. |
| `std::string textoNormalizado(const TextEditor & editor,const std::string & original)` | Devuelve el texto del editor quitando el salto de línea final que agrega el control cuando el contenido original no terminaba en uno. |
| `std::string rutaCorta(const std::string & ruta)` | Devuelve una forma corta de la ruta: `carpeta/archivo`, o solo el archivo si no tiene carpeta padre. |
| `std::string minusculasAscii(std::string s)` | Devuelve la cadena con los caracteres ASCII pasados a minúsculas. |
| `std::string normalizarRutaComparacion(const std::string & ruta)` | Normaliza una ruta para compararla: forma canónica o normalizada léxicamente, con separadores `/`. Devuelve una cadena vacía si la entrada está vacía. |

## GUI/EfectosGUI

Ventanas del editor dedicadas a efectos visuales. Contiene el taller de efectos, que permite configurar perfiles de partículas y clips de animación de `Transform` y guardarlos como archivos JSON en los assets del proyecto.

### [`GUI/EfectosGUI/AnimacionesParticulasInterface.h`](../../FunshiEngineGL/src/GUI/EfectosGUI/AnimacionesParticulasInterface.h)

#### `class AnimacionesParticulasInterface`

Ventana del editor (taller de efectos) derivada de `GeneralUserInterface` con dos vistas: una edita un perfil de partículas propio (vida, velocidad, aceleración, rozamiento, textura y curvas de tamaño y color) y lo genera como `.json` en `Particulas/`; la otra edita un `ClipAnimacion` y lo guarda como `.anim.json` en `Animaciones/`. No depende de la selección de la escena y permite cargar archivos existentes arrastrándolos.

| Función | Descripción |
|---|---|
| `AnimacionesParticulasInterface()` | Constructor: registra la ventana con el nombre `WindowNames::AnimacionesParticulas`, cerrada por defecto y sin flags de ImGui. |
| `void contentGUI() override` | Dibuja el contenido de la ventana: una barra con un selector segmentado entre partículas y animaciones, la vista elegida y, si existe, el mensaje de la última operación coloreado como error o éxito. |
| `void printGUI() override` | Dibuja la ventana con el estilo de los paneles si está abierta, delegando el contenido en `contentGUI`. |
| `void pestanaParticulas()` | Dibuja la vista de partículas: datos generales, curvas de tamaño y de color, y la zona de carga y generación del archivo. |
| `void pestanaAnimaciones()` | Dibuja la vista de animaciones: nombre y bucle del clip, la lista de keyframes con su tiempo, easing y canales opcionales, botones para agregar y quitar keyframes, la zona para cargar un `.anim.json` arrastrado y el botón que genera el clip. |
| `void dibujarDatosGenerales()` | Dibuja la caja de datos generales del perfil (nombre, rangos de vida y velocidad, aceleración, rozamiento) y el campo de textura, que acepta por arrastre una imagen válida guardando su ruta relativa y permite quitarla. |
| `void dibujarCurvaTamanos()` | Dibuja la curva de tamaños al nacer: un campo para la cantidad de puntos (0 a 64), que redimensiona la lista rellenando con 1, y un campo por punto. |
| `void dibujarCurvaColores()` | Dibuja la curva de colores al nacer: un campo para la cantidad de puntos (0 a 64), que redimensiona la lista rellenando con blanco opaco, y un selector RGBA por punto. |
| `void dibujarZonaCarga()` | Dibuja la caja de archivo: un destino de arrastre que carga un perfil `.json` en el editor e informa el resultado, el campo del nombre de archivo y el botón que llama a `generarPerfil`. |
| `void generarPerfil()` | Guarda el perfil en `Particulas/<nombre>.json` dentro de la raíz de assets del proyecto y deja el resultado en el mensaje de la ventana. Falla con mensaje de error si el nombre está vacío o tiene caracteres no permitidos, si no hay proyecto abierto, si el archivo ya existe o si no se puede escribir. |
| `void generarClipAnimacion()` | Guarda el clip en `Animaciones/<nombre>.anim.json` dentro de la raíz de assets, o sobrescribe el archivo cargado si el nombre coincide con su base, y deja el resultado en el mensaje de la ventana. Falla con mensaje de error si el nombre queda vacío, tiene caracteres no permitidos, no hay proyecto abierto o no se puede escribir. |

### [`GUI/EfectosGUI/AnimacionesParticulasInterface.cpp`](../../FunshiEngineGL/src/GUI/EfectosGUI/AnimacionesParticulasInterface.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool esJson(const char * ruta)` | Indica si la ruta tiene extensión `.json`, comparando sin distinguir mayúsculas de minúsculas. |
| `std::string quitarSufijoClip(std::string nombre)` | Quita del nombre el sufijo `.anim.json` o, si no lo tiene, `.json` (sin distinguir mayúsculas de minúsculas) y devuelve el resultado. |

## GUI/Escenas

Ventana del editor para administrar las escenas de un proyecto. Lista las escenas del índice, permite abrir, crear, renombrar, duplicar, borrar y marcar la escena inicial mediante diálogos modales, y pregunta si guardar los cambios antes de cambiar de escena. Accede al proyecto solo a través de callbacks inyectados.

### [`GUI/Escenas/PanelEscenas.h`](../../FunshiEngineGL/src/GUI/Escenas/PanelEscenas.h)

#### `struct AccionesEscenas`

Conjunto de callbacks que conectan `PanelEscenas` con el gestor de proyectos: obtener el índice de escenas y la escena actual, consultar si hay cambios sin guardar, y abrir, crear, duplicar, renombrar, borrar y marcar como inicial una escena. Las operaciones devuelven `false` y un mensaje de error cuando fallan.

#### `class PanelEscenas`

Ventana `GeneralUserInterface` "Escenas" que lista las escenas del proyecto con filtro de búsqueda, resalta la abierta y marca la inicial, y ofrece un menú contextual por escena. Gestiona los diálogos modales de nombre, borrado y cambios sin guardar, que se dibujan aunque la ventana esté cerrada, y difiere la apertura o creación de escenas hasta `procesarOperacionDiferida`.

| Función | Descripción |
|---|---|
| `explicit PanelEscenas(bool visible)` | Crea la ventana con el nombre `WindowNames::Escenas`, la visibilidad indicada y sin flags de ImGui; queda sin acciones conectadas. |
| `void setAcciones(AccionesEscenas acciones)` | Asigna los callbacks que conectan el panel con el proyecto. |
| `void setIconosGUI(IconosGUI * iconos)` | Asigna el proveedor de iconos usado para el icono de escena de cada fila; puede ser `nullptr`. |
| `bool conectado() const` | Devuelve `true` si hay un callback de índice asignado, es decir, si hay un proyecto conectado. |
| `const IndiceEscenas::Indice * indice() const` | Devuelve un puntero al índice de escenas del proyecto, o `nullptr` si el panel no está conectado. |
| `std::string actual() const` | Devuelve el identificador de la escena abierta, o una cadena vacía si el panel no está conectado. |
| `std::string nombreActual() const` | Devuelve el nombre visible de la escena abierta, o una cadena vacía si el panel no está conectado. |
| `void solicitarAbrir(const std::string & id)` | Solicita abrir la escena `id`. No hace nada si no hay conexión, el panel está bloqueado o ya es la escena actual; si hay cambios sin guardar abre el diálogo de confirmación y, si no, programa la apertura diferida. |
| `void solicitarNueva()` | Vacía el campo de nombre y abre el diálogo de nueva escena, salvo que el panel no esté conectado o esté bloqueado. |
| `void procesarOperacionDiferida()` | Ejecuta la apertura o creación de escena confirmada durante el frame, guardando antes si así se eligió, y limpia la operación diferida. Si la acción falla deja un aviso localizado con el error para mostrar en la ventana. |
| `bool hayOperacionDiferida() const` | Devuelve `true` si hay una apertura o creación de escena esperando a `procesarOperacionDiferida`. |
| `void contentGUI() override` | Dibuja la barra superior con el botón de nueva escena y el campo de búsqueda, el aviso de error si existe y la caja que contiene la lista de escenas. |
| `void printGUI() override` | Si el panel está conectado, dibuja la ventana cuando está visible (con su contenido deshabilitado mientras está bloqueado) y después dibuja los diálogos activos aunque la ventana esté cerrada. |
| `void setBloqueado(bool bloqueado)` | Bloquea o desbloquea el panel; bloqueado no permite abrir ni crear escenas y su contenido se muestra deshabilitado. |
| `bool bloqueado() const` | Devuelve `true` si el panel está bloqueado. |
| `void dibujarLista()` | Dibuja una fila por cada escena que pasa el filtro, con icono, resaltado de la abierta y marca de inicial. Doble clic o la opción Abrir solicitan abrirla, y el menú contextual permite renombrar, duplicar, marcar como inicial o borrar; el borrado se deshabilita para la escena abierta o la única. Muestra una nota si el filtro no tiene resultados. |
| `void dibujarDialogos()` | Abre el popup del diálogo solicitado en el frame y dibuja el diálogo activo. Si el popup se cerró desde fuera, por ejemplo con Escape, olvida el diálogo y la operación asociada. |
| `void dialogoNombre(const char * titulo,Dialogo tipo)` | Dibuja el modal con campo de nombre para crear, renombrar o duplicar una escena. Al aceptar recorta y valida el nombre; para una escena nueva programa la creación (pasando antes por el diálogo de cambios sin guardar si corresponde) y para renombrar o duplicar invoca la acción y muestra el error si falla. |
| `void dialogoBorrar()` | Dibuja el modal de confirmación de borrado de la escena objetivo; al confirmar invoca la acción de borrado y cierra el diálogo, o muestra el error si falla. |
| `void dialogoCambiosSinGuardar()` | Dibuja el modal que pregunta qué hacer con los cambios de la escena actual: Guardar o Descartar programan la operación diferida con o sin guardado, y Cancelar o Escape la descartan. |
| `void pedirDialogo(Dialogo d)` | Marca `d` como diálogo activo, indica que su popup debe abrirse en el próximo dibujo y limpia el error. |
| `void cerrarDialogo()` | Desactiva el diálogo, limpia el error y cierra el popup ImGui actual. |
| `std::string validarNombre(const std::string & nombre,const std::string & idIgnorar) const` | Valida un nombre de escena y devuelve el mensaje de error localizado si está vacío, contiene caracteres no válidos en nombres de archivo o coincide con otra escena distinta de `idIgnorar`; devuelve una cadena vacía si es válido. |
| `void ejecutarPendiente(bool guardar)` | Convierte la operación elegida (abrir o crear) en la operación diferida, copiando el identificador, el nombre objetivo y si debe guardarse antes; no hace nada si no hay operación. |
| `std::string nombreDe(const std::string & id) const` | Devuelve el nombre de la escena con identificador `id`, o el propio `id` si no está en el índice. |

#### `enum PanelEscenas::Dialogo`

Diálogo modal activo del panel: `Ninguno`, `Nueva`, `Renombrar`, `Duplicar`, `Borrar` o `CambiosSinGuardar`.

#### `enum PanelEscenas::Pendiente`

Operación que se ejecuta tras responder al diálogo de cambios sin guardar o que queda diferida hasta el final del frame: `Ninguno`, `Abrir` o `Crear`.

### [`GUI/Escenas/PanelEscenas.cpp`](../../FunshiEngineGL/src/GUI/Escenas/PanelEscenas.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::string recortar(const std::string & s)` | Devuelve la cadena sin espacios, tabulaciones ni saltos de línea al principio y al final; devuelve una cadena vacía si solo contiene esos caracteres. |
| `const char * idPopup(int dialogo)` | Devuelve el identificador ImGui fijo (`###dlgEscena...`) del popup correspondiente al índice de diálogo dado, o una cadena vacía para el índice 0. |
| `std::string tituloPopup(Texto texto,int dialogo)` | Devuelve el título localizado de `texto` concatenado con el identificador fijo del popup, de modo que el título visible puede cambiar de idioma sin cambiar el identificador ImGui. |

## GUI/EspaciosTrabajo

Espacios de trabajo a pantalla completa del editor, que se eligen con `EspacioTrabajoEditor`: el editor de grafos de estados de animación (`EditorAnimaciones`), el editor de sprites píxel a píxel (`EditorSprites`) y el taller de efectos de pantalla GLSL (`EditorEfectos`). Incluye el explorador visual de sprites con miniaturas asíncronas y su lógica pura de listado y selección.

### [`GUI/EspaciosTrabajo/EditorAnimaciones.h`](../../FunshiEngineGL/src/GUI/EspaciosTrabajo/EditorAnimaciones.h)

#### `class EditorAnimaciones`

Espacio de trabajo a pantalla completa para crear y editar grafos de estados de animación (`.animgraph.json`). Muestra un lienzo de nodos y transiciones con zoom y paneo, un panel con el objeto vinculado, los archivos y los parámetros, un inspector del estado o la transición seleccionados y una vista previa en vivo con `MaquinaEstadosAnimacion`; guarda en disco y asigna el grafo a `Animador2D`, `AnimadorTransform` o `AnimadorEsqueletico`, pidiendo confirmación antes de perder cambios.

| Función | Descripción |
|---|---|
| `EditorAnimaciones()` | Crea el editor con un grafo nuevo cuyo estado inicial es de tipo `Sprite2D`. |
| `~EditorAnimaciones()` | Libera la textura de la vista previa. |
| `EditorAnimaciones(const EditorAnimaciones &) = delete` | Constructor de copia eliminado: `EditorAnimaciones` no se puede copiar. |
| `EditorAnimaciones & operator =(const EditorAnimaciones &) = delete` | Operador de asignación por copia eliminado: `EditorAnimaciones` no se puede copiar. |
| `void setSceneRegistry(SceneRegistry * scene)` | Fija la escena donde se buscan los objetos vinculados. |
| `void configurarProyecto(const std::string & raizAssets,DimensionProyecto dimension)` | Reinicia el editor para un proyecto: fija la dimensión, desvincula el objeto, descarta acciones pendientes, filtros, la textura de vista previa y el explorador de sprites, crea un grafo con el tipo por defecto del proyecto y vuelve a escanear sus archivos. |
| `void setDimensionProyecto(DimensionProyecto dimension)` | Cambia la dimensión del proyecto y, si el grafo es el vacío por defecto, ajusta el tipo de su estado inicial (`Sprite2D` en 2D, `Esqueletico` en 3D). |
| `DimensionProyecto dimensionProyecto() const` | Devuelve la dimensión (2D o 3D) del proyecto configurado. |
| `const std::vector<std::string> & archivosGrafoProyecto() const` | Devuelve las rutas absolutas de los archivos `.animgraph.json` encontrados en el proyecto. |
| `const GrafoAnimacion & grafoActual() const` | Devuelve el grafo de animación que se está editando. |
| `void abrirParaObjeto(GameObject * objeto)` | Vincula el objeto y abre el grafo que ya tiene asignado su animador; si no tiene o no se puede cargar, crea un grafo nuevo del tipo del animador con el estado inicial configurado a partir del componente (frames, textura, clip, velocidad, mezcla). |
| `bool abrirArchivo(const std::string & rutaAbsoluta)` | Carga el grafo desde el archivo JSON, lo reemplaza, actualiza nombre y selección, marca el grafo como guardado y reinicia la vista previa. Devuelve `false` y muestra el error si la carga falla. |
| `static ModoConfirmacionGrafo evaluarConfirmacion(bool sucio,bool vacioPorDefecto,AccionPendienteGrafo accion)` | Decide cómo tratar una acción: `GuardarODescartar` si hay cambios sin guardar, `ConfirmarNuevo` si se pide un grafo nuevo y el actual no es el vacío por defecto, y `EjecutarDirecto` en los demás casos o sin acción. |
| `void solicitarNuevoGrafo()` | Crea un grafo nuevo de inmediato o, si corresponde confirmación, lo deja como acción en espera y pide abrir el modal. |
| `void solicitarAbrirArchivo(const std::string & rutaAbsoluta)` | Abre el archivo de inmediato o lo deja en espera de confirmación si hay cambios sin guardar; no hace nada si la ruta está vacía o es el mismo archivo abierto sin cambios. |
| `void solicitarAbrirParaObjeto(GameObject * objeto)` | Abre el grafo del objeto de inmediato o guarda su id como acción en espera de confirmación si hay cambios sin guardar. |
| `AccionPendienteGrafo accionPendiente() const` | Devuelve la acción que espera confirmación. |
| `bool modalConfirmacionPendiente() const` | Devuelve `true` si el modal de confirmación debe abrirse en el próximo dibujo. |
| `void renderizarPantallaCompleta(float x,float y,float ancho,float alto)` | Reconfigura o reescanea el proyecto si cambió la raíz de assets, avanza la vista previa y dibuja en el rectángulo dado una ventana fija con la barra superior (Ctrl+S guarda), el panel izquierdo, el lienzo central y el inspector con la vista previa, más el explorador de sprites y los modales. |
| `bool tieneCambiosSinGuardar() const` | Devuelve `true` si el grafo tiene cambios sin guardar. |
| `const std::string & rutaAbierta() const` | Devuelve la ruta del archivo abierto, o vacía si el grafo no se guardó. |
| `TipoEstadoAnimacion tipoPorDefectoProyecto() const` | Devuelve `Sprite2D` en proyectos 2D y `Esqueletico` en proyectos 3D. |
| `void nuevoGrafo()` | Crea un grafo nuevo con el tipo de estado por defecto del proyecto. |
| `void nuevoGrafo(TipoEstadoAnimacion tipoInicial)` | Reemplaza el grafo por uno por defecto con el estado inicial del tipo dado, lo selecciona, vacía la ruta abierta, restablece el nombre `controlador` y reinicia la vista previa. |
| `bool guardarActual()` | Si el archivo abierto conserva su nombre lo sobrescribe y recarga el grafo en los animadores del objeto vinculado que lo usan; si no, guarda con `guardarComo`. Devuelve `false` y muestra el error si la escritura falla. |
| `bool guardarComo(const std::string & nombreBase)` | Crea la carpeta `Animaciones` si falta y escribe el grafo como `<nombre>.animgraph.json`, que pasa a ser el archivo abierto. Devuelve `false` y muestra el error si falla. |
| `void asignarAObjetoVinculado()` | Guarda el grafo si hace falta y asigna su ruta relativa al animador del objeto vinculado, marcándolo como modificado; informa un error si no hay objeto o no tiene animador. |
| `GameObject * resolverObjetoVinculado() const` | Devuelve el objeto de la escena con el id vinculado, o `nullptr`. |
| `void refrescarArchivosProyecto()` | Recorre de forma recursiva la raíz de assets y rearma, ordenadas, las listas de grafos (`.animgraph.json`), clips (`.anim.json`) y texturas (`.png`, `.jpg`, `.jpeg`, `.tga`), y calcula la forma canónica de cada grafo, con la que la lista resalta el abierto. |
| `void dibujarBarraSuperior()` | Dibuja la barra con el nombre del grafo y su marca de cambios, los botones Nuevo, Guardar, agregar estado, Centrar vista y Asignar al objeto, y el mensaje de estado. |
| `void dibujarPanelIzquierdo(float ancho)` | Dibuja el panel izquierdo con el selector de objeto vinculado, la lista filtrable de grafos del proyecto y la edición de parámetros, cuyos valores también controlan la vista previa en vivo. |
| `void dibujarCanvasCentral()` | Dibuja el lienzo con grilla, zoom y paneo, las transiciones como arcos con manija arrastrable, el nodo Cualquier Estado y los nodos de estado con sus puertos, y gestiona arrastrar nodos, crear, seleccionar y borrar transiciones y el menú contextual. |
| `void dibujarInspectorDerecho(float ancho)` | Dibuja el inspector del estado seleccionado (nombre, tipo, textura y frames, clip, velocidad, mezcla, huesos) o de la transición seleccionada (mezcla, curva y condiciones), aplicando los cambios al grafo. |
| `void dibujarVistaPrevia(float ancho)` | Dibuja la vista previa con el estado activo, los botones de pausa y reinicio y, para estados de sprite, el cuadro actual de la textura sobre un damero. |
| `void actualizarPreview(float dt)` | Si la vista previa se reproduce, evalúa las transiciones de la máquina y, para estados de sprite, avanza los cuadros según los FPS, repitiendo en bucle o marcando el fin del clip. Antes de evaluar invalida los índices de la máquina, porque el editor modifica el grafo en el lugar. |
| `void asegurarTexturaPreview(const std::string & rutaTextura)` | Carga como textura de vista previa la imagen indicada o, si está vacía, la del `SpriteRenderer` del objeto vinculado; no hace nada si ya está cargada y libera la anterior al cambiar. |
| `void liberarTexturaPreview()` | Destruye la textura de la vista previa en el backend de render y olvida su ruta y dimensiones. |
| `void sincronizarPreviewMaquina(bool reiniciar=false)` | Con `reiniciar`, reinicia la máquina de vista previa con el grafo y vuelve el cuadro a cero; si no, solo actualiza su referencia al grafo. |
| `void marcarSucio()` | Marca el grafo con cambios sin guardar y actualiza la referencia de la máquina de vista previa. |
| `bool grafoEsVacioPorDefecto() const` | Devuelve `true` si el grafo no se guardó, no tiene cambios y tiene a lo sumo un estado, sin transiciones ni parámetros. |
| `void limpiarEstadoInteraccion()` | Cancela cualquier arrastre de nodo o manija, la creación de transiciones y el menú contextual del lienzo. |
| `void ejecutarAccionPendiente()` | Limpia la acción en espera y la ejecuta: crea un grafo nuevo, abre el archivo guardado o abre el grafo del objeto si todavía existe. |
| `void dibujarModales()` | Dibuja el modal de confirmación: para un grafo nuevo ofrece Crear nuevo o Cancelar; con cambios sin guardar ofrece Guardar (y continuar si se guardó), Descartar o Cancelar. |

#### `enum EditorAnimaciones::AccionPendienteGrafo`

Acción que espera confirmación del usuario: `Ninguna`, `NuevoGrafo`, `AbrirArchivo` o `AbrirObjeto`.

#### `enum EditorAnimaciones::ModoConfirmacionGrafo`

Resultado de evaluar una acción: `EjecutarDirecto`, `ConfirmarNuevo` (pedir confirmación para reemplazar el grafo) o `GuardarODescartar` (hay cambios sin guardar).

### [`GUI/EspaciosTrabajo/EditorAnimaciones.cpp`](../../FunshiEngineGL/src/GUI/EspaciosTrabajo/EditorAnimaciones.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::string aMinusculas(std::string s)` | Devuelve una copia de `s` con cada carácter ASCII pasado a minúscula. |
| `bool terminaCon(const std::string & texto,const std::string & sufijo)` | Devuelve `true` si `texto` termina con `sufijo`. |
| `std::string quitarSufijoGrafo(std::string nombre)` | Devuelve el nombre sin la extensión `.animgraph.json` o `.json`, sin distinguir mayúsculas; si no tiene ninguna, lo devuelve tal cual. |
| `std::string carpetaAnimacionesProyecto()` | Devuelve la carpeta `Animaciones` bajo la raíz de assets fijada o, si no hay, bajo el directorio actual. |
| `const char * nombreTipoEstado(TipoEstadoAnimacion t)` | Devuelve el nombre visible del tipo de estado: `Sprite 2D`, `Transform` o `Esqueletico`. |
| `const char * nombreTipoParam(TipoParametroAnimacion t)` | Devuelve el nombre visible del tipo de parámetro: `Bool`, `Int`, `Float` o `Trigger`. |
| `const char * nombreOperador(OperadorCondicionAnim op)` | Devuelve el texto visible del operador de una condición de transición (`es true`, `==`, `>=`, `disparado`, etc.). |
| `void dibujarPuntaFlecha(ImDrawList * dl,ImVec2 punta,GeometriaGrafoAnimacion::Vec2Anim tangente,ImU32 color,float tamano)` | Dibuja un triángulo relleno con vértice en `punta`, orientado según la tangente y del tamaño indicado. |
| `void dibujarArcoCuadratico(ImDrawList * dl,ImVec2 pIni,ImVec2 ctrl,ImVec2 pFin,ImVec2 pMid,GeometriaGrafoAnimacion::Vec2Anim tangMid,GeometriaGrafoAnimacion::Vec2Anim tangFin,ImU32 color,float grosor,float escalaFlecha)` | Dibuja una curva Bézier cuadrática entre los puntos inicial y final con su punto de control, y puntas de flecha en el punto medio y en el extremo final. |
| `bool tieneAlgunAnimador(GameObject * obj)` | Devuelve `true` si el objeto tiene un componente `Animador2D`, `AnimadorTransform` o `AnimadorEsqueletico`. |
| `bool esTemaOscuro()` | Devuelve `true` si el color de texto del estilo de ImGui es claro, lo que indica un tema oscuro. |
| `ImVec4 acentoConAlfa(float alfa)` | Devuelve el color de acento del estilo (el de `CheckMark`) con el alfa indicado. |
| `ImVec4 colorConAlfa(const ImVec4 & base,float alfa)` | Devuelve el color base con el alfa reemplazado. |
| `ImU32 textoSobre(const ImVec4 & fondo)` | Devuelve un color de texto oscuro o claro legible sobre el fondo indicado según su luminancia. |
| `void dibujarFondoAjedrez(ImDrawList * dl,const ImVec2 & minP,const ImVec2 & maxP,float celda)` | Rellena el rectángulo con un patrón de damero de celdas del tamaño dado, con tonos según el tema claro u oscuro. |

### [`GUI/EspaciosTrabajo/EditorAnimacionesModales.cpp`](../../FunshiEngineGL/src/GUI/EspaciosTrabajo/EditorAnimacionesModales.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool rutasMismoArchivo(const std::string & a,const std::string & b)` | Devuelve `true` si ambas rutas no vacías son iguales o apuntan al mismo archivo según su forma canónica. |

### [`GUI/EspaciosTrabajo/EditorEfectos.h`](../../FunshiEngineGL/src/GUI/EspaciosTrabajo/EditorEfectos.h)

#### `class EditorEfectos`

Espacio de trabajo Efectos para editar efectos de pantalla. Lista los shaders de fragmento del proyecto, permite crear uno desde una plantilla, editarlo con resaltado GLSL y verlo compilado en vivo con `VistaPreviaEfecto` sobre una imagen de prueba con los uniforms que declara; puede agregarlo como componente `EfectoPantalla` al objeto seleccionado.

| Función | Descripción |
|---|---|
| `EditorEfectos()` | Crea el editor con una `VistaPreviaEfecto` sobre el backend de render activo. |
| `~EditorEfectos()` | Llama a `destruir`, liberando los recursos de la vista previa. |
| `void configurarProyecto(const std::string & raizAssets)` | Fija la raíz de assets del proyecto, cierra el documento abierto, limpia mensajes y errores de compilación y vuelve a listar los shaders. |
| `void bindEditor(SceneRegistry * escena,EditorController * editor)` | Fija la escena y el controlador del editor que se usan para agregar el efecto al objeto seleccionado. |
| `void setTextureManager(TextureManager * texturas)` | Fija el gestor de texturas que usa la vista previa para cargar imágenes. |
| `bool abrirArchivo(const std::string & rutaAbsoluta)` | Abre el shader indicado; si hay cambios sin guardar lo deja en espera y pide confirmación. Devuelve `true` si ya estaba abierto o quedó abierto, y `false` si quedó en espera o falló. |
| `void renderizarPantallaCompleta(float x,float y,float ancho,float alto)` | Dibuja en el rectángulo indicado una ventana fija con la barra superior, la lista de shaders, el editor de texto en el centro, la vista previa a la derecha y los modales. |
| `void destruir()` | Libera los recursos de GL de la vista previa y marca que debe recompilarse; debe llamarse con el contexto de GL vivo. |
| `bool tieneCambiosSinGuardar() const` | Devuelve `true` si hay un archivo abierto cuyo texto difiere del guardado. |
| `const std::string & rutaAbierta() const` | Devuelve la ruta del shader abierto, o vacía si no hay ninguno. |
| `void refrescarLista(bool forzar)` | Recorre la raíz de assets (omitiendo carpetas ocultas y `build`) y lista ordenados hasta 500 archivos de efecto; sin `forzar`, lo hace como máximo cada dos segundos. |
| `void abrirAhora(const std::string & ruta)` | Abre el archivo en un `DocumentoTexto` y crea un editor de texto GLSL con la paleta según el tema; marca para recompilar y limpia los valores de prueba. Si no se puede abrir, muestra el error. |
| `bool guardar()` | Escribe el texto del editor en el archivo abierto, conservando la ausencia de salto de línea final del original. Devuelve `false` si no hay archivo o la escritura falla. |
| `void crearNuevo()` | Crea en la carpeta `Efectos` un archivo con la plantilla de efecto y el nombre ingresado, refresca la lista y lo abre; informa un error si el nombre es inválido, el archivo ya existe o no se puede escribir. |
| `void agregarAlSeleccionado()` | Agrega al objeto seleccionado, mediante un comando deshacible, un `EfectoPantalla` con el shader abierto y sus parámetros inicializados con los valores de prueba. |
| `void dibujarBarraSuperior()` | Dibuja la barra con el nombre del shader y su marca de cambios, los botones Nuevo, Guardar (habilitado con cambios) y Recargar, y el último mensaje. |
| `void dibujarLista(float alto)` | Dibuja el panel izquierdo con el buscador y la lista de shaders por ruta relativa, resaltando el abierto; un clic en una fila lo abre. |
| `void dibujarEstadoVacio()` | Dibuja una tarjeta centrada que indica que se debe elegir un shader. |
| `void dibujarBarraEstado()` | Dibuja el pie del editor con el nombre del archivo y la línea, columna y total de líneas del cursor. |
| `void dibujarEditor(float alto)` | Dibuja el editor de texto GLSL (o el estado vacío), recarga el archivo si cambió en disco sin cambios locales, guarda con Ctrl+S, marca para recompilar al editar y muestra los errores de compilación y la barra de estado. |
| `void dibujarVista(float alto)` | Recompila el fragmento tras 400 ms sin cambios, refleja sus uniforms y dibuja la vista previa 16:9 con el estado de compilación, la imagen de prueba, intensidad, pausa de tiempo, parámetros genéricos, valores de prueba y el botón para agregarlo al objeto seleccionado. |
| `void dibujarValoresPrueba()` | Dibuja una sección con un campo por cada uniform reflejado según su tipo (flotante, vectores, color o textura) para editar los valores de prueba. |
| `void dibujarModales()` | Dibuja el modal para crear un efecto nuevo con su nombre de archivo y el modal de cambios sin guardar con las opciones Guardar, Descartar o Cancelar antes de abrir otro archivo. |

### [`GUI/EspaciosTrabajo/EditorEfectosVista.cpp`](../../FunshiEngineGL/src/GUI/EspaciosTrabajo/EditorEfectosVista.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool esImagen(const std::string & ruta)` | Devuelve `true` si la extensión es `.png`, `.jpg`, `.jpeg`, `.bmp` o `.tga`. |
| `void sincronizarPaletaEditor(TextEditor & editor)` | Aplica al editor de texto la paleta oscura o clara según el tema actual, con el fondo del color de campo de los widgets. |

### [`GUI/EspaciosTrabajo/EditorSprites.h`](../../FunshiEngineGL/src/GUI/EspaciosTrabajo/EditorSprites.h)

#### `enum HerramientaSprite`

Herramienta activa del editor de sprites: `Pincel`, `Borrador`, `Cubeta`, `Cuentagotas`, `Linea`, `Rectangulo`, `Elipse` o `Seleccion`.

#### `class EditorSprites`

Espacio de trabajo a pantalla completa para crear y editar sprites PNG píxel a píxel u hojas de sprites. Mantiene un `LienzoSprite` con deshacer y rehacer sincronizado con una textura de GPU, herramientas de dibujo con simetría, selección rectangular, colores primario y secundario con paleta y recientes, transformaciones, lista de imágenes del proyecto y vista previa animada; al guardar invalida la textura en el `TextureManager` para recargarla en el motor.

| Función | Descripción |
|---|---|
| `EditorSprites()` | Crea el editor con un lienzo transparente de 32×32 píxeles. |
| `~EditorSprites()` | Libera la textura de GPU del lienzo. |
| `EditorSprites(const EditorSprites &) = delete` | Constructor de copia eliminado: `EditorSprites` no se puede copiar. |
| `EditorSprites & operator =(const EditorSprites &) = delete` | Operador de asignación por copia eliminado: `EditorSprites` no se puede copiar. |
| `void setTextureManager(TextureManager * manager)` | Fija el gestor de texturas cuyas entradas se invalidan al guardar un sprite. |
| `void setOnSpriteGuardado(std::function<void (const std::string &)> cb)` | Fija el callback opcional que recibe la ruta absoluta de cada PNG guardado. |
| `bool abrirArchivo(const std::string & rutaAbsoluta)` | Refresca la lista de archivos y carga la imagen en el lienzo, actualizando nombre y encuadre. Devuelve `false` y muestra el error si no se pudo cargar. |
| `void nuevoLienzo(int ancho,int alto,ColorPixel relleno={0, 0, 0, 0})` | Crea en memoria un lienzo de las dimensiones dadas relleno con el color indicado, sin archivo asociado y con el nombre `nuevo_sprite`. |
| `void renderizarPantallaCompleta(float x,float y,float ancho,float alto)` | Reconfigura o reescanea el proyecto si cambió la raíz de assets, sincroniza la textura del lienzo y dibuja en el rectángulo dado una ventana fija con atajos, barra superior, paneles laterales, lienzo central y modales. |
| `void configurarProyecto(const std::string & raizAssets)` | Reinicia el editor para un proyecto: cancela trazos, selección y modales, crea un lienzo transparente de 32×32 sin cambios y vuelve a escanear las imágenes de la raíz indicada. |
| `bool tieneCambiosSinGuardar() const` | Devuelve `true` si el lienzo tiene cambios sin guardar. |
| `const std::string & rutaAbierta() const` | Devuelve la ruta del archivo abierto, o vacía si el lienzo no se guardó. |
| `const std::vector<std::string> & archivosProyecto() const` | Devuelve las rutas absolutas de las imágenes encontradas en el proyecto. |
| `bool guardarActual()` | Si el archivo abierto conserva su nombre, sobrescribe el PNG y notifica su recarga; si no, guarda con `guardarComo`. Devuelve `false` y muestra el error si la escritura falla. |
| `bool guardarComo(const std::string & nombreBase)` | Crea la carpeta `Sprites` si falta, guarda el lienzo como `<nombre>.png`, lo deja como archivo abierto y notifica la recarga de la textura. Devuelve `false` y muestra el error si falla. |
| `void notificarRecargaTextura(const std::string & rutaAbsoluta)` | Invalida la textura en el gestor de texturas por su ruta absoluta y relativa e invoca el callback de sprite guardado. |
| `void refrescarArchivosProyecto()` | Recorre de forma recursiva la raíz de assets y rearma, ordenada, la lista de imágenes `.png`, `.jpg`, `.jpeg`, `.bmp` y `.tga`, y calcula la forma canónica de cada una, con la que la lista resalta la abierta. |
| `void sincronizarTexturaGpu()` | Si cambió la versión o el tamaño del lienzo, actualiza su textura RGBA con filtrado al más cercano en el backend de render, recreándola cuando cambian las dimensiones. |
| `void liberarTexturaGpu()` | Destruye la textura del lienzo en el backend de render y reinicia sus dimensiones y versión. |
| `void encuadrarEnCanvas(float canvasAncho,float canvasAlto)` | Calcula un zoom entero (entre 1 y 32) que deja el sprite en el 78 % del área del lienzo y lo centra. |
| `void manejarAtajosTeclado()` | Sin campo de texto activo, atiende Ctrl+S (guardar), Ctrl+Z y Ctrl+Y (deshacer y rehacer), las teclas de cada herramienta, X (intercambiar colores), Escape (quitar la selección) y Suprimir (borrar la selección). |
| `void dibujarBarraSuperior()` | Dibuja la barra con el nombre del archivo y su marca de cambios, los botones Nuevo, Guardar, Deshacer, Rehacer y Encuadrar y el mensaje de estado. |
| `void dibujarPanelIzquierdo()` | Dibuja el panel izquierdo con las herramientas y sus opciones (tamaño, relleno, simetrías, borrar selección), las transformaciones (voltear, rotar, redimensionar) y la lista filtrable de imágenes del proyecto. |
| `void dibujarCanvasCentral()` | Dibuja el lienzo con zoom centrado en el cursor y paneo, fondo de damero, la textura, las grillas de píxeles y de hoja de sprites, aplica la herramienta activa al dibujar (clic derecho toma el color) y muestra la vista previa de figuras, el cursor y un indicador inferior. |
| `void dibujarPanelDerecho()` | Dibuja el panel derecho con los colores primario y secundario, la paleta base, los colores recientes y la vista previa animada de la hoja de sprites con sus FPS. |
| `void dibujarModales()` | Dibuja el modal de sprite nuevo (ancho, alto y fondo transparente) y el de redimensionar (nuevo tamaño, con o sin reescalado al más cercano). |
| `ColorPixel colorPrimarioPx() const` | Devuelve el color primario convertido a bytes RGBA. |
| `ColorPixel colorSecundarioPx() const` | Devuelve el color secundario convertido a bytes RGBA. |
| `void setColorPrimario(ColorPixel c)` | Fija el color primario a partir de un color en bytes RGBA. |
| `void registrarColorReciente(ColorPixel c)` | Mueve o inserta el color al principio de los recientes, sin duplicados y con un máximo de 12. |

### [`GUI/EspaciosTrabajo/EditorSprites.cpp`](../../FunshiEngineGL/src/GUI/EspaciosTrabajo/EditorSprites.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::string aMinusculas(std::string s)` | Devuelve una copia de `s` con cada carácter ASCII pasado a minúscula. |
| `std::string quitarExtensionPng(std::string nombre)` | Devuelve el nombre sin la extensión `.png` (sin distinguir mayúsculas); si no la tiene, lo devuelve tal cual. |
| `std::string carpetaSpritesProyecto()` | Devuelve la carpeta `Sprites` bajo la raíz de assets fijada o, si no hay, bajo el directorio actual. |
| `const char * nombreHerramienta(HerramientaSprite h)` | Devuelve el nombre visible de la herramienta con su atajo, por ejemplo `Pincel (B)`. |
| `std::uint8_t floatAByte(float v)` | Convierte un componente de color en [0, 1] a un byte en [0, 255], redondeado y acotado. |
| `bool esTemaOscuro()` | Indica si el tema activo de ImGui es oscuro, comparando la luminancia del color de texto con 0,5. |
| `ImVec4 acentoConAlfa(float alfa)` | Devuelve el color de acento del estilo de ImGui (`ImGuiCol_CheckMark`) con la opacidad `alfa`. |
| `ImVec4 colorConAlfa(const ImVec4 & base,float alfa)` | Devuelve el color `base` con su canal alfa reemplazado por `alfa`. |
| `void dibujarFondoAjedrez(ImDrawList * dl,const ImVec2 & minP,const ImVec2 & maxP,float celda)` | Dibuja en `dl` un fondo de cuadros alternados de lado `celda` dentro del rectángulo `minP`-`maxP`, con tonos claros u oscuros según el tema activo del editor. |

### [`GUI/EspaciosTrabajo/EspacioTrabajo.h`](../../FunshiEngineGL/src/GUI/EspaciosTrabajo/EspacioTrabajo.h)

#### `enum EspacioTrabajoEditor`

Espacio de trabajo activo del editor, que se elige desde la barra de herramientas: `Escena`, `Animaciones`, `Sprites` o `Efectos`.

### [`GUI/EspaciosTrabajo/ExploradorSprites.h`](../../FunshiEngineGL/src/GUI/EspaciosTrabajo/ExploradorSprites.h)

#### `class ExploradorSprites`

Diálogo modal reutilizable para navegar las carpetas de assets del proyecto con miniaturas y elegir una imagen (opcionalmente como hoja de sprites con columnas y filas) o varias imágenes sueltas. Decodifica las miniaturas en el pool compartido de hilos y las sube como texturas desde el hilo de render.

| Función | Descripción |
|---|---|
| `ExploradorSprites() = default` | Constructor por defecto: explorador cerrado, sin carpeta ni miniaturas. |
| `~ExploradorSprites()` | Llama a `liberarMiniaturas`, destruyendo las texturas de miniaturas. |
| `ExploradorSprites(const ExploradorSprites &) = delete` | Constructor de copia eliminado: `ExploradorSprites` no se puede copiar. |
| `ExploradorSprites & operator =(const ExploradorSprites &) = delete` | Operador de asignación por copia eliminado: `ExploradorSprites` no se puede copiar. |
| `void abrir(const std::string & raizAssets,const std::string & rutaRelativaInicial="",int columnasActual=1,int filasActual=1)` | Abre el explorador bajo `raizAssets`: si hay ruta inicial navega a su carpeta y la preselecciona, si no conserva la última carpeta visitada (acotada a la raíz); toma columnas y filas actuales (hoja de sprites si alguna es mayor que 1) y lista la carpeta. |
| `bool dibujar(ExploradorSpritesDatos::Resultado & out)` | Sube las miniaturas decodificadas y dibuja el modal con migas, buscador, subcarpetas, grilla de miniaturas seleccionables y opciones de hoja de sprites. Devuelve `true` en el cuadro en que el usuario confirma (botón o doble clic) y deja la elección en `out`; al cerrarlo libera las miniaturas. |
| `void liberarMiniaturas()` | Invalida las decodificaciones en curso incrementando la generación, descarta las ya listas y destruye en el backend de render todas las texturas de miniaturas. |
| `void reiniciarProyecto()` | Libera las miniaturas y vuelve el estado completo (raíz, carpeta, filtro, entradas, selección y opciones de hoja de sprites) a sus valores iniciales. |
| `void recargarEntradas()` | Vuelve a listar las subcarpetas e imágenes de la carpeta actual aplicando el filtro de texto. |
| `void drenarMiniaturasListas()` | Toma hasta seis miniaturas decodificadas por cuadro, descarta las de generaciones anteriores o ya cargadas y crea sus texturas RGBA con filtrado al más cercano. |
| `Rendering::Backend::Handle obtenerMiniatura(const std::string & rutaAbsoluta)` | Devuelve la textura de miniatura de la imagen si ya existe; si no, encola en el pool compartido su decodificación con `stbi_load` y reducción a 128 píxeles por lado, y devuelve `kInvalidHandle` mientras tanto. |

#### `struct ExploradorSprites::MiniaturaDecodificada`

Miniatura decodificada en segundo plano: ruta, generación en que se pidió, dimensiones y píxeles RGBA de hasta 128 píxeles por lado.

#### `struct ExploradorSprites::EstadoMiniaturasAsync`

Estado compartido con las tareas de decodificación: mutex, cola de miniaturas listas y contador atómico de generación que invalida los pedidos anteriores.

### [`GUI/EspaciosTrabajo/ExploradorSpritesDatos.h`](../../FunshiEngineGL/src/GUI/EspaciosTrabajo/ExploradorSpritesDatos.h)

#### `struct ExploradorSpritesDatos::Entrada`

Entrada del listado del explorador: nombre, ruta relativa a la raíz de assets (con `/`), ruta absoluta y si es una carpeta.

#### `struct ExploradorSpritesDatos::Resultado`

Elección confirmada en el explorador: si se confirmó, si la imagen se usa como hoja de sprites con sus columnas y filas y las rutas relativas elegidas.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline std::string aMinusculas(std::string texto)` | Devuelve el texto convertido a minúsculas. |
| `inline bool esImagenSprite(const std::string & ruta)` | Devuelve `true` si la extensión es `.png`, `.jpg`, `.jpeg`, `.tga` o `.bmp`, sin distinguir mayúsculas. |
| `inline bool coincideFiltro(const std::string & nombre,const std::string & filtro)` | Devuelve `true` si el filtro está vacío o aparece en el nombre sin distinguir mayúsculas. |
| `inline std::filesystem::path acotarACarpetaRaiz(const std::string & raizAssets,const std::string & carpeta)` | Devuelve la carpeta canónica si existe y está dentro de `raizAssets`; si no existe, está vacía o queda por encima de la raíz, devuelve la raíz. Con raíz vacía devuelve una ruta vacía. |
| `inline std::vector<Entrada> listarCarpeta(const std::string & raizAssets,const std::string & carpetaActual,const std::string & filtro="")` | Lista la carpeta actual acotada a la raíz: primero las subcarpetas y luego las imágenes de sprite, cada grupo ordenado por nombre sin distinguir mayúsculas, omitiendo ocultos y aplicando el filtro. |
| `inline std::vector<std::string> partesMigas(const std::string & raizAssets,const std::string & carpetaActual)` | Devuelve los segmentos de la ruta para las migas de navegación: el nombre de la raíz (o `Assets`) seguido de cada carpeta hasta la actual. |
| `inline std::string rutaDesdeMiga(const std::string & raizAssets,const std::vector<std::string> & partes,int indice)` | Devuelve la ruta absoluta de la carpeta correspondiente a la miga `indice` (0 = la raíz). |
| `inline void aplicarSeleccionClick(std::vector<std::string> & seleccion,std::string & ancla,const std::vector<std::string> & ordenImagenes,const std::string & ruta,bool conCtrl,bool conShift)` | Aplica un clic sobre una imagen: con Shift y ancla selecciona el rango entre ambas, con Ctrl alterna la imagen y sin modificadores la deja como única selección; actualiza el ancla salvo en el rango. |

## GUI/Estadisticas

Superposición de estadísticas de rendimiento sobre la vista de escena del editor. Formatea los contadores promediados del cuadro (render, sombras y física) y los dibuja con ImGui.

### [`GUI/Estadisticas/OverlayEstadisticas.h`](../../FunshiEngineGL/src/GUI/Estadisticas/OverlayEstadisticas.h)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::vector<std::string> lineas(const Rendering::EstadisticasCuadro & promedio)` | Devuelve las líneas de texto localizadas del recuadro de estadísticas a partir de los contadores promediados: tiempo de cuadro y FPS, dibujo (ms, llamadas, triángulos), objetos dibujados y descartados, sombras (y mapas reutilizados si los hay), física (con aviso si llegó al tope de subpasos) y otras llamadas de dibujo. |
| `void dibujar(ImDrawList * lista,float x,float y,float ancho,float alto)` | Dibuja en la `ImDrawList` un recuadro semitransparente con las líneas de las estadísticas promedio globales en la esquina superior izquierda del rectángulo dado, recortado a él; no hace nada si la lista es nula o el rectángulo mide menos de 40 píxeles de lado. |

### [`GUI/Estadisticas/OverlayEstadisticas.cpp`](../../FunshiEngineGL/src/GUI/Estadisticas/OverlayEstadisticas.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::string miles(unsigned long long n)` | Convierte el número a texto insertando un espacio como separador de miles (por ejemplo, 1234567 da "1 234 567"). |

## GUI/Estado

Paneles y utilidades del editor que informan el estado del motor: el registro de la Consola con el toolchain externo, el estado de los scripts de la escena y los diagnósticos, más la consulta de si ImGui captura el teclado o el mouse. Incluye lógica pura (sin ImGui) para formatear barras de progreso y agrupar líneas del registro.

### [`GUI/Estado/BarraProgresoTexto.h`](../../FunshiEngineGL/src/GUI/Estado/BarraProgresoTexto.h)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline int porcentaje(std::size_t hecha,std::size_t total)` | Calcula el porcentaje entero en `[0, 100]` de `hecha` sobre `total`, acotando `hecha` a `total`. Devuelve 0 cuando `total` es 0. |
| `inline std::string formatear(std::size_t hecha,std::size_t total,std::size_t ancho=10)` | Construye una barra de texto de `ancho` caracteres con `#` proporcionales al porcentaje de `hecha` sobre `total` y el resto en espacios. Devuelve una cadena vacía si `total` es 0. |

### [`GUI/Estado/EstadoInterfazImGui.h`](../../FunshiEngineGL/src/GUI/Estado/EstadoInterfazImGui.h)

#### `class EstadoInterfazImGui`

Implementación de `IEstadoInterfaz` que consulta el contexto de ImGui para saber si la interfaz captura el teclado o el mouse. Es el único punto del motor que lee ese estado de ImGui; el resto usa la interfaz abstracta.

| Función | Descripción |
|---|---|
| `bool capturaTeclado() const override` | Devuelve `true` si ImGui pide el teclado (`WantCaptureKeyboard`) o si hay algún menú o popup abierto. Devuelve `false` si no existe contexto de ImGui. |
| `bool capturaMouse() const override` | Devuelve `true` si ImGui pide el mouse (`WantCaptureMouse`); devuelve `false` si no existe contexto de ImGui. |
| `std::string motivoCapturaTeclado() const override` | Devuelve una descripción legible de qué widget retiene el teclado, delegando en `motivoDeCaptura`; sin contexto de ImGui devuelve "sin captura". |

### [`GUI/Estado/EstadoInterfazImGui.cpp`](../../FunshiEngineGL/src/GUI/Estado/EstadoInterfazImGui.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::string motivoDeCaptura()` | Devuelve un texto que identifica qué retiene el teclado en ImGui, en orden de prioridad: un popup modal (con su nombre), cualquier menú o popup abierto, un campo de texto en edición o un widget activo (con el nombre de su ventana); si no hay ninguno devuelve "sin captura". |

### [`GUI/Estado/LineasConsola.h`](../../FunshiEngineGL/src/GUI/Estado/LineasConsola.h)

#### `enum LineasConsola::Nivel`

Nivel de severidad de una línea del registro de la Consola: `Info`, `Aviso` o `Error`; su valor entero se usa como índice en los filtros y contadores por nivel.

#### `struct LineasConsola::Linea`

Línea del registro de la Consola: nivel, hora local formateada (o vacía), texto en una sola línea, detalle ampliado que se muestra al elegirla y cantidad de repeticiones agrupadas.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline std::vector<Linea> agrupar(const std::vector<Linea> & lineas)` | Agrupa las líneas con el mismo nivel y texto en una sola, sumando sus repeticiones. Cada grupo conserva la posición, la hora y el detalle de su última aparición, de modo que el resultado mantiene el orden de llegada. |
| `inline std::string unaLinea(std::string texto)` | Devuelve el texto con los saltos de línea, retornos de carro y tabulaciones reemplazados por espacios. |
| `inline std::string horaLocal(const std::string & fechaUtc)` | Convierte una fecha UTC en formato ISO 8601 (`AAAA-MM-DDTHH:MM:SS...`) a la hora local de la máquina con formato `HH:MM:SS`. Devuelve una cadena vacía si la fecha no se puede interpretar o convertir. |

### [`GUI/Estado/StatusBarInterface.h`](../../FunshiEngineGL/src/GUI/Estado/StatusBarInterface.h)

#### `class StatusBarInterface`

Panel de registro del editor, derivado de `GeneralUserInterface`, que se dibuja en la pestaña "Registro" de la Consola. Muestra el toolchain externo (compilador C++, javac, libjvm, caché de artefactos), el estado de los scripts de la escena y los diagnósticos, con filtros por nivel, búsqueda, copia al portapapeles y limpieza con respaldo recuperable del archivo de log.

| Función | Descripción |
|---|---|
| `const std::vector<LineasConsola::Linea> & obtenerLineasCacheadas()` | Devuelve las líneas agrupadas del registro, reconstruyéndolas con `recogerLineas` solo si cambió la revisión de diagnósticos, el estado local, el idioma, si hay una escena y pasaron 500 ms desde el último refresco, o si llegó el resultado asíncrono del toolchain (que toma bajo su mutex). |
| `std::vector<LineasConsola::Linea> recogerLineas()` | Arma la lista de líneas del registro: datos del toolchain (lanza su sondeo asíncrono en `MotorHilos` la primera vez, o lo hace en línea si no puede encolarlo), el estado de cada `Script` de la escena, los últimos 500 diagnósticos y el mensaje temporal. Agrupa repetidos, actualiza los contadores por nivel y devuelve el resultado. |
| `void limpiarRegistro()` | Copia el contenido actual del archivo de log de diagnósticos al archivo de respaldo, vacía el registro global con `limpiarTodo` y deselecciona la línea elegida. |
| `void recuperarRegistro()` | Lee hasta 10000 eventos del archivo de respaldo, los inserta antes del contenido actual del registro de diagnósticos y vacía el archivo de respaldo. |
| `void revisarArchivoLog()` | Si el archivo del registro de diagnósticos cambió, recalcula la ruta del respaldo (mismo nombre con extensión `.respaldo.jsonl`) y determina si existe un respaldo no vacío. |
| `std::string textoRegistroVisible(bool soloElegida)` | Devuelve como texto plano las líneas que pasan los filtros de nivel y búsqueda, con la hora entre corchetes y el detalle debajo; con `soloElegida` incluye solo la línea seleccionada. |
| `explicit StatusBarInterface(bool stateGUI)` | Construye el panel con el nombre de ventana `WindowNames::Status`, la visibilidad inicial `stateGUI` y sin banderas de ventana. |
| `void bindScene(SceneRegistry * scene)` | Asocia la escena cuyos scripts se listan en el registro; si cambia, invalida la caché de líneas. |
| `void setEditorEventBus(EditorEventBus * bus)` | Guarda el puntero no propietario al `EditorEventBus` del editor. |
| `void setEstadoCompilacion(bool enCurso,const std::string & actual,std::size_t hecha,std::size_t total,const std::vector<ScriptRuntime::ResultadoCarga> & resultados,bool overlayProgreso,bool overlayResultado)` | Recibe el estado de carga de scripts: mientras hay progreso válido genera un mensaje temporal con barra y porcentaje, y guarda el script actual, el avance y los resultados, invalidando la caché si cambiaron. Los parámetros de overlay se ignoran. |
| `void mostrarMensaje(const std::string & mensaje)` | Muestra `mensaje` como línea temporal del registro durante 4 segundos. |
| `void dibujarBarraRegistro()` | Dibuja la barra de controles del registro: botones Limpiar, Recuperar (solo si hay respaldo) y Copiar, los filtros por nivel con su cantidad y ayuda emergente, y el campo de búsqueda alineado a la derecha. |
| `void contentGUI() override` | Dibuja las líneas filtradas del registro como filas con símbolo de nivel, hora, texto recortado e insignia de repeticiones; permite elegir una fila para ver su detalle en un campo seleccionable, copiar con Ctrl+C o menú contextual, y muestra un aviso si no hay mensajes o resultados. Solo dibuja las líneas que caen en la ventana, con `ImGuiListClipper` en dos tramos de alto uniforme; la elegida, más alta por su detalle, se dibuja aparte entre ambos, y la línea con el menú contextual abierto se dibuja aunque quede fuera de la ventana. |
| `void printGUI() override` | No dibuja ventana propia: solo descuenta el tiempo del mensaje temporal y lo borra al vencer, invalidando la caché de líneas. |
| `std::size_t lineasDibujadas() const` | Devuelve cuántas líneas del registro dibujó el último `contentGUI()`: las que caen en la ventana, la elegida y la que tiene su menú contextual abierto. |

#### `struct StatusBarInterface::EstadoToolchainAsync`

Estado compartido entre `StatusBarInterface` y la tarea de `MotorHilos` que sondea las herramientas externas: un mutex, una bandera `listo` y los datos `ScriptRuntime::EstadoHerramientas` obtenidos.

### [`GUI/Estado/StatusBarInterface.cpp`](../../FunshiEngineGL/src/GUI/Estado/StatusBarInterface.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::string conFormato(const char * formato,const std::string & valor)` | Aplica `snprintf` con la cadena de formato `formato` y `valor` como único argumento `%s`, en un búfer de 1024 caracteres, y devuelve el resultado. |
| `Linea info(std::string texto)` | Crea una `Linea` de nivel `Info` con el texto dado convertido a una sola línea. |
| `Nivel nivelDe(NivelDiagnostico nivel)` | Traduce un `NivelDiagnostico` al nivel de la Consola: `Advertencia` pasa a `Aviso`, `Error` y `Critico` pasan a `Error`, y el resto a `Info`. |
| `std::string claveLinea(const Linea & l)` | Devuelve la clave que identifica una línea del registro, formada por su nivel numérico y su texto separados por el carácter `\x1f`; se usa para recordar la línea elegida. |
| `bool esClaveDe(const Linea & l,const std::string & clave)` | Indica si `clave` es la clave de la línea (la que devuelve `claveLinea`) sin armar la cadena. |

## GUI/Export

Interfaz de exportación de juegos del editor. El diálogo modal `ExportDialog` recoge la configuración (plataforma Linux, Windows o Android, nombres, icono, firma digital y opciones de Android), lanza `GameExporter` en un pool de hilos propio y muestra el progreso y el resultado a partir del estado de dominio `EstadoExportacion`.

### [`GUI/Export/ExportDialog.h`](../../FunshiEngineGL/src/GUI/Export/ExportDialog.h)

#### `class ExportDialog`

Diálogo modal de exportación de un juego. Mantiene los campos del formulario (nombres, plataforma, icono, firma, opciones y dispositivo de Android), lanza la exportación con `GameExporter` en un `MotorHilos` propio, recibe por colas protegidas con mutex los mensajes, el progreso y el final desde el hilo de exportación y delega el estado del proceso en `EstadoExportacion`, limitándose a dibujarlo.

| Función | Descripción |
|---|---|
| `explicit ExportDialog(const std::string & proyectoActual="")` | Crea el diálogo para el proyecto indicado y rellena el nombre del ejecutable, el de la exportación y el paquete Android con valores derivados de él. |
| `~ExportDialog()` | Destruye primero el exportador, esperando a su hilo de trabajo, antes de liberar el mutex y las colas. |
| `void render()` | Procesa las colas del hilo de exportación y dibuja el modal con la vista correspondiente (sin botón de cierre mientras exporta); al cerrarse marca `debeCerrarse`. |
| `void setProyectoActual(const std::string & proyecto)` | Cambia el proyecto a exportar y vuelve a aplicar los nombres por defecto derivados de él. |
| `void seleccionarPlataformaAndroid(bool desplegarAlFinalizar=false)` | Selecciona Android como plataforma, ajusta el nombre de la exportación, fija modo depuración sin App Bundle, consulta en segundo plano los dispositivos adb y, si se pide, programa instalar y abrir la app al terminar cuando haya un dispositivo. |
| `const std::string & proyecto() const` | Devuelve el nombre del proyecto a exportar; vacío si no hay ninguno. |
| `const EstadoExportacion & estado() const` | Devuelve el estado de la exportación (fase, resultado, progreso y mensaje). |
| `void iniciarExportacion()` | Comprueba las precondiciones del proyecto, arma la configuración de `GameExporter` con los datos del formulario (incluidas las opciones de Android), valida icono y firma y lanza la exportación en un pool de un hilo con callbacks que encolan mensajes. Si algo falla, deja el error en el estado sin exportar. |
| `Vista vista() const` | Devuelve la vista correspondiente a la fase actual del estado de exportación. |
| `bool debeCerrarse() const` | Devuelve `true` cuando el diálogo se cerró; su dueño debe consultarlo después de `render` y recién entonces destruirlo. |
| `void aplicarValoresPorDefectoProyecto()` | Si hay proyecto, rellena el nombre del ejecutable con el del proyecto, el de la exportación con el sufijo `Export` y el paquete Android como `com.funshi.<nombre>`. |
| `void refrescarDispositivosAndroid()` | Encola en el pool compartido una consulta de los dispositivos adb en estado `device`, salvo que ya haya una en curso; el resultado se recoge en `procesarColas`. |
| `void encolarLog(const std::string & msg)` | Encola un mensaje de registro bajo el mutex; se llama desde el hilo de exportación. |
| `void encolarProgreso(float p,const std::string & etapa)` | Encola un avance de progreso con su etapa bajo el mutex; se llama desde el hilo de exportación. |
| `void encolarFinalizado(bool exito,const std::string & msg)` | Encola el aviso de fin con su resultado y mensaje bajo el mutex; se llama desde el hilo de exportación. |
| `void procesarColas()` | En el hilo de interfaz, incorpora la lista de dispositivos adb si llegó y vuelca al `EstadoExportacion` los mensajes, avances y avisos de fin encolados. |
| `void renderFormulario()` | Dibuja el formulario: proyecto, nombres, plataforma e icono, firma digital según la plataforma (Authenticode, keystore de Android o GPG), opciones de Android con selección de dispositivo y estado de dependencias, el error de precondiciones y los botones Exportar, Exportar y ejecutar y Cancelar. |
| `void renderProgreso()` | Dibuja la vista de progreso: nombre de la exportación, indicador giratorio con la etapa, barra de progreso, registro y botón Cerrar deshabilitado mientras exporta. |
| `void renderResultado()` | Dibuja el resultado con su mensaje copiable; si fue una exportación Android exitosa con APK, ofrece instalarlo y ejecutarlo en el dispositivo y muestra el resultado del despliegue. Permite exportar otra vez o cerrar. |
| `void renderSpinner(float radius=16.0f,float thickness=3.0f)` | Dibuja un arco animado de tres cuartos de círculo como indicador de actividad y reserva su espacio en el diseño. |

#### `enum ExportDialog::Vista`

Vista que muestra el diálogo según la fase de la exportación: `Formulario` (configuración), `Progreso` (exportación en curso) o `Resultado` (terminada con éxito o error).

#### `struct ExportDialog::LogMsg`

Mensaje de registro encolado desde el hilo de exportación.

#### `struct ExportDialog::ProgresoMsg`

Avance encolado desde el hilo de exportación: fracción de progreso y nombre de la etapa.

#### `struct ExportDialog::FinalizadoMsg`

Aviso de fin encolado desde el hilo de exportación: si terminó con éxito y el mensaje final.

#### `struct ExportDialog::EstadoAdbAsync`

Estado compartido de la consulta asíncrona de dispositivos adb: mutex, si hay una consulta en curso, si hay resultado listo y los dispositivos encontrados.

### [`GUI/Export/ExportDialog.cpp`](../../FunshiEngineGL/src/GUI/Export/ExportDialog.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::string slugPaqueteAndroid(const std::string & nombre)` | Devuelve el nombre en minúsculas con solo caracteres alfanuméricos, para formar un nombre de paquete Android; antepone `juego` si queda vacío o empieza con un dígito. |

### [`GUI/Export/ExportDialogVistas.cpp`](../../FunshiEngineGL/src/GUI/Export/ExportDialogVistas.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `void campoRutaSistema(const char * label,const char * id,char * buffer,std::size_t tamano,const char * pista,bool conQuitar)` | Dibuja un campo de ruta etiquetado con botón Buscar, que abre el selector de archivos del sistema y copia la ruta elegida al buffer, y opcionalmente un botón Quitar que lo vacía. |

## GUI/FileManagerGUI

Paneles del explorador de archivos del proyecto. `TreeFilesInterface` muestra el árbol de carpetas y `ContentFolderInterface` las entradas de la carpeta seleccionada en tarjetas; comparten la selección de `FileManager` y utilidades para crear, renombrar, mover, copiar e importar elementos y publicar sus reubicaciones en el bus de eventos del editor.

### [`GUI/FileManagerGUI/CarpetaPadre.h`](../../FunshiEngineGL/src/GUI/FileManagerGUI/CarpetaPadre.h)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline std::string rutaCarpetaPadre(const std::string & pathRoot,const std::string & pathName,const std::string & nombreRaiz)` | Devuelve la ruta de la carpeta padre de la carpeta visible (`pathRoot`), o una cadena vacía si la carpeta visible es la raíz del proyecto o falta algún dato; la usa el botón para subir de nivel del panel de contenido. |

### [`GUI/FileManagerGUI/ContentFolderInterface.h`](../../FunshiEngineGL/src/GUI/FileManagerGUI/ContentFolderInterface.h)

#### `class ContentFolderInterface`

Panel de contenido del explorador de archivos, derivado de `GeneralUserInterface`. Muestra en tarjetas las entradas de la carpeta seleccionada (con caché por fecha de modificación del directorio), con barra de migas, búsqueda y tamaño, y permite crear carpetas, archivos y scripts, renombrar, eliminar, arrastrar para mover o copiar, importar desde el sistema y abrir archivos en el editor que corresponda.

| Función | Descripción |
|---|---|
| `std::string crearNuevoElemento()` | Crea el elemento pedido en la carpeta visible: una carpeta con `CrearCarpeta`, o un archivo con el nombre indicado; si es un script agrega la extensión del lenguaje (`.cpp`, `.java`, `.rs`, `.kt`) y lo rellena con la plantilla de componente de `FileManager`. Devuelve una cadena vacía si lo creó o el motivo del error. |
| `void dibujarBarra(FileSelection * sel)` | Dibuja la barra del panel: botón para subir a la carpeta padre (desactivado en la raíz), migas de la ruta relativa al proyecto que navegan al pulsarlas, campo de búsqueda y control deslizante del tamaño de las tarjetas. |
| `void irACarpeta(FileSelection * sel,const std::string & ruta)` | Navega a la carpeta de `ruta`: la fija como ruta visible, anula la carpeta actual para que el árbol la vuelva a resolver, incrementa el contador de cambios e invalida la caché. |
| `void recorrer(const std::string & path)` | Dibuja las tarjetas de la carpeta `path`, volviendo a listar el directorio solo si cambió la ruta o su fecha de modificación. Cada tarjeta permite seleccionar, abrir con doble clic (carpetas, animaciones, sprites, texto en el editor del motor, aplicación configurada o del sistema), menú contextual de abrir, renombrar y eliminar, y arrastrar y soltar para mover o copiar con Ctrl. |
| `void importarRutas(const std::vector<std::string> & rutas,const std::string & destino)` | Copia las rutas recibidas a la carpeta `destino` con `ImportarArchivos::pegar`, invalida la caché, incrementa el contador si se copiaron carpetas y muestra en la barra de estado la cantidad importada o el primer error. |
| `void atenderPegadoDelSistema(const std::string & destino)` | Si la ventana tiene foco, no hay un campo de texto activo y se pulsa Ctrl+V, importa a `destino` los archivos del portapapeles del sistema; muestra un aviso en la barra de estado si no hay servicio de portapapeles, no está disponible o no contiene archivos. |
| `void invalidarCache()` | Invalida la caché de entradas para forzar un nuevo listado del directorio en el próximo cuadro. |
| `ContentFolderInterface(bool stateGUI,FileManager * fileManager)` | Constructor: registra la ventana con el nombre `WindowNames::ShowFolder`, su visibilidad inicial y el `FileManager` que provee el árbol y la selección. |
| `void setIconosGUI(IconosGUI * iconosG)` | Asigna el proveedor de iconos usado en tarjetas y menús. |
| `void setEditorEventBus(EditorEventBus * bus)` | Asigna el bus de eventos del editor donde se publican aperturas de archivos y reubicaciones. |
| `void setStatusBar(StatusBarInterface * barra)` | Asigna la barra de estado donde se muestran los mensajes de importación y portapapeles. |
| `void setConsultaArchivoAbierto(std::function<int (const std::string &)> consulta)` | Asigna la función que, dada una ruta, indica si el archivo está abierto en otro panel, para marcar su tarjeta. |
| `void initGUI() override` | Abre la ventana y dibuja sus menús y modales: menú contextual para crear script, carpeta o archivo y copiar carpetas o archivos existentes, modal de nombre del elemento nuevo, modal de renombrar, modal de aplicación externa por extensión, selector del tipo de script y modales de confirmación para eliminar archivos y carpetas. |
| `void contentGUI() override` | Ejecuta las eliminaciones confirmadas (navegando a la carpeta padre si se borra la visible), importa los archivos soltados desde el sistema, atiende Ctrl+V, dibuja la barra y la grilla, y habilita una zona para soltar elementos sobre el espacio vacío. El clic izquierdo en el vacío limpia la selección y el derecho abre el menú de creación. |
| `void endGUI() override` | Cierra la ventana de ImGui y restaura el estilo. |
| `void printGUI() override` | Refresca el árbol de `FileManager` si cambió el contador o hubo cambios externos, y dibuja la ventana en cada cuadro para que conserve su posición en el dock; el contenido se dibuja si está visible o hay carpeta seleccionada. |

### [`GUI/FileManagerGUI/ContentFolderInterface.cpp`](../../FunshiEngineGL/src/GUI/FileManagerGUI/ContentFolderInterface.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::string tipoLegible(const FileManager::EntradaDirectorio & entrada)` | Devuelve el tipo legible de una entrada del explorador para mostrarlo en su tarjeta: carpeta, material, prefab, modelo 3D, imagen, audio, tileset, partículas, animación, interfaz HTML, script C++/Java/Rust/Kotlin o proyecto, o la extensión en mayúsculas si el tipo no se reconoce. |

### [`GUI/FileManagerGUI/CrearCarpeta.h`](../../FunshiEngineGL/src/GUI/FileManagerGUI/CrearCarpeta.h)

#### `struct CrearCarpeta::Resultado`

Resultado de crear una carpeta: si se creó y, si no, el motivo para mostrar al usuario.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline bool nombreValido(const std::string & nombre)` | Devuelve `true` si el nombre no está vacío, no es `.` ni `..` y no contiene `/` ni `\`. |
| `inline Resultado crear(FileManager * fileManager,const std::string & rutaPadre,const std::string & nombre)` | Crea la carpeta `nombre` dentro de `rutaPadre` con `FileManager::crearCarpeta` e incrementa el contador de cambios de la selección. Devuelve un `Resultado` con el motivo si no hay proyecto, el nombre está vacío, contiene separadores, ya existe un elemento con ese nombre o el sistema de archivos rechaza la creación. |

### [`GUI/FileManagerGUI/ImportarArchivos.h`](../../FunshiEngineGL/src/GUI/FileManagerGUI/ImportarArchivos.h)

#### `struct ImportarArchivos::Resultado`

Resultado de importar archivos o carpetas: cantidad de elementos copiados, cuántos eran carpetas, ruta final de cada copia y motivo de cada origen que no se pudo copiar.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline Resultado pegar(FileManager * fileManager,const std::string & destino,const std::vector<std::string> & rutas)` | Copia cada ruta de origen a `destino` con un nombre libre generado por `FileManager::nombreUnico`, como carpeta o archivo según corresponda. Devuelve el `Resultado` con las copias realizadas y los errores. |

### [`GUI/FileManagerGUI/MigasRuta.h`](../../FunshiEngineGL/src/GUI/FileManagerGUI/MigasRuta.h)

#### `struct MigasRuta::Parte`

Segmento de la barra de migas: nombre visible y ruta absoluta acumulada hasta ese segmento.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline std::string sinSeparadorFinal(std::string ruta)` | Devuelve la ruta sin separadores finales, conservando al menos un carácter. |
| `inline std::vector<Parte> partes(const std::string & raiz,const std::string & nombreRaiz,const std::string & actual)` | Divide la ruta `actual` en segmentos de migas a partir de la raíz del proyecto, con `nombreRaiz` como primer segmento; si la ruta no está dentro de la raíz devuelve un único segmento con su último componente. |

### [`GUI/FileManagerGUI/RenombrarElemento.h`](../../FunshiEngineGL/src/GUI/FileManagerGUI/RenombrarElemento.h)

#### `struct RenombrarElemento::Resultado`

Resultado del modal de renombrar: si se confirmó, la ruta del elemento, el nombre nuevo y si es una carpeta.

#### `class RenombrarElemento::Modal`

Modal de renombrar compartido por el árbol y el panel de contenido: guarda la ruta del elemento, si es carpeta y el texto editado, y devuelve el nombre confirmado solo en el cuadro de la confirmación.

| Función | Descripción |
|---|---|
| `void solicitar(const std::string & rutaCompleta,bool esCarpeta,const std::string & nombreActual)` | Registra el elemento a renombrar y precarga el nombre actual; el modal se abre en la siguiente llamada a `dibujar`. |
| `bool activo() const` | Devuelve `true` si hay un elemento registrado esperando a renombrarse. |
| `Resultado dibujar()` | Dibuja el modal de renombrar si hay un elemento registrado: campo con el nombre seleccionado y botones Renombrar (o Enter) y Cancelar (o Escape). Devuelve un `Resultado` confirmado solo en el cuadro en que se confirma; si el modal se cerró por otra vía descarta el pedido. |

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline std::string rutaConNombreNuevo(const std::string & ruta,const std::string & nombreNuevo)` | Devuelve la ruta con su último componente reemplazado por `nombreNuevo`. |
| `inline void publicarReubicacion(EditorEventBus * bus,const std::string & rutaAnterior,const std::string & rutaNueva)` | Publica en el bus un evento `ArchivosReubicados` con la ruta anterior y la nueva; no hace nada si el bus es nulo. |
| `inline bool ejecutar(FileManager * fileManager,EditorEventBus * bus,const std::string & ruta,const std::string & nombreNuevo)` | Renombra el elemento de `ruta` a `nombreNuevo` con `FileManager::renombrar` y publica la reubicación en el bus. Devuelve `false` si el nombre está vacío, no cambia la ruta o el renombrado falla. |

### [`GUI/FileManagerGUI/RevisionFiltroArbol.h`](../../FunshiEngineGL/src/GUI/FileManagerGUI/RevisionFiltroArbol.h)

#### `class RevisionFiltroArbol`

Decide cuándo el panel del árbol de archivos vuelve a recorrer las carpetas para la cantidad de elementos, las subcarpetas y el filtro del buscador: cuando el árbol se rescaneó, cuando es otro árbol, cuando cambió el texto o cuando el panel no se dibujó en el cuadro anterior.

| Función | Descripción |
|---|---|
| `void invalidar() noexcept` | Marca que el árbol cambió: la próxima consulta pide recalcular. |
| `bool necesitaRecalcular(const void * arbol,const char * filtro,int cuadro)` | Devuelve `true` si hay que recalcular en el cuadro `cuadro` con ese árbol y ese filtro (un filtro nulo cuenta como vacío), y registra lo usado para la próxima consulta. |

### [`GUI/FileManagerGUI/SoltarEnCarpeta.h`](../../FunshiEngineGL/src/GUI/FileManagerGUI/SoltarEnCarpeta.h)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline bool ctrlOCmd()` | Devuelve `true` si Ctrl o la tecla Super (Cmd) están pulsadas. |
| `inline bool soltarEnCarpeta(FileManager * fileManager,EditorEventBus * eventoArchivos,const std::string & origen,const std::string & destFolder,bool copiar,std::string * origenCarpetaOut=nullptr)` | Mueve o copia (según `copiar`) el elemento `origen` dentro de `destFolder`. En un movimiento publica `ArchivosReubicados`; si tiene éxito incrementa el contador de cambios y devuelve en `origenCarpetaOut` la carpeta de origen. Devuelve `false` si faltan datos, el destino es la misma carpeta o la operación falla. |

### [`GUI/FileManagerGUI/TreeFilesInterface.h`](../../FunshiEngineGL/src/GUI/FileManagerGUI/TreeFilesInterface.h)

#### `class TreeFilesInterface`

Panel de árbol del explorador de archivos, derivado de `GeneralUserInterface`. Muestra las carpetas del proyecto como un árbol con filtro de búsqueda y cantidad de elementos, guarda el estado de expansión por ruta, y permite crear, renombrar, eliminar y arrastrar carpetas; sincroniza la carpeta seleccionada con el panel de contenido a través de `FileSelection`.

| Función | Descripción |
|---|---|
| `TreeFilesInterface(bool stateGUI,FileManager * fileManager)` | Constructor: registra la ventana con el nombre `WindowNames::BrowseFile`, toma el árbol de `FileManager` y deja expandida la carpeta raíz. |
| `TreeFilesInterface(const TreeFilesInterface &) = delete` | Constructor de copia eliminado: `TreeFilesInterface` no se puede copiar. |
| `TreeFilesInterface & operator =(const TreeFilesInterface &) = delete` | Operador de asignación por copia eliminado: `TreeFilesInterface` no se puede asignar. |
| `void setIconosGUI(IconosGUI * iconosG)` | Asigna el proveedor de iconos usado en filas y menús. |
| `void setEditorEventBus(EditorEventBus * bus)` | Asigna el bus de eventos del editor donde se publican las reubicaciones de archivos. |
| `void initGUI() override` | Abre la ventana y dibuja sus modales: confirmación para eliminar una carpeta (resuelta contra el árbol vigente), creación de carpeta nueva y renombrado, que actualiza la ruta visible y las rutas expandidas y pide un nuevo escaneo. |
| `void contentGUI() override` | Refresca el árbol si cambió el contador o hubo cambios externos, aplica la navegación solicitada, dibuja la barra con botón de crear y búsqueda, la caja de la carpeta raíz con su árbol de filas y ejecuta al final la eliminación diferida, soltando antes la selección si estaba dentro de la rama borrada. |
| `void endGUI() override` | Cierra la ventana de ImGui y restaura el estilo. |
| `void printGUI() override` | Dibuja la ventana en cada cuadro para que conserve su posición en el dock y su contenido solo si está visible. |
| `void refrescarArbol()` | Vuelve a escanear el árbol de `FileManager`, toma el árbol nuevo, descarta la eliminación encolada, registra el contador de cambios ya procesado y marca el filtro para recalcularlo. |
| `void aplicarNavegacionPendiente()` | Aplica la navegación solicitada en la selección: resuelve la ruta contra el árbol actual, la fija como carpeta actual y visible, y expande todos sus padres. |
| `TreeIG::RowResult drawFolderRow(File * element,bool wasOpen)` | Dibuja la fila de una carpeta: fondo de selección, flecha si tiene subcarpetas (abierta a la fuerza al filtrar), icono, nombre y cantidad de elementos. El clic la selecciona, puede arrastrarse como origen y recibe elementos soltados. Devuelve si el nodo quedó abierto y si se alternó. |
| `void prepararFiltro()` | Si cambió el árbol o el texto del buscador, o si el panel no se dibujó en el cuadro anterior, recorre el árbol y calcula, para cada carpeta, la cantidad de hijos y si tiene subcarpetas; con filtro activo marca como visibles las carpetas que coinciden y sus padres, y si no hay coincidencias lo indica. Si nada cambió, conserva lo calculado. |
| `void menuCarpeta(Carpeta * carpeta)` | Dibuja el menú contextual de una carpeta con opciones para renombrar y eliminar (salvo en la raíz) y crear una subcarpeta. |
| `void destinoSoltar(Carpeta * carpeta)` | Convierte el último elemento en destino de arrastre: muestra un aviso al pasar con una ruta arrastrada y, al soltar, mueve el elemento a la carpeta con `soltarEnCarpeta`. |
| `void dibujarMenuCrear()` | Dibuja el menú del botón de crear para la carpeta seleccionada (o la raíz): nueva carpeta o nuevo script; el script se solicita al panel de contenido, que se trae al frente. |
| `std::string etiquetaCarpeta(Carpeta * carpeta) const` | Devuelve el nombre a mostrar de una carpeta: el nombre visible de la raíz del proyecto si es la raíz, o su nombre de carpeta en otro caso. |

### [`GUI/FileManagerGUI/TreeFilesInterface.cpp`](../../FunshiEngineGL/src/GUI/FileManagerGUI/TreeFilesInterface.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::string rutaDe(Carpeta * c)` | Devuelve la ruta completa de una carpeta del árbol (`pathRoot` + separador + `pathName`). |
| `std::string rutaDeElemento(File * elemento)` | Devuelve la ruta completa de un elemento del árbol de archivos. |
| `void limpiarYLiberarSubarbol(ArbolEnlazado<File * > * arbol,Position<File * > * p,std::set<std::string> & openPaths)` | Recorre el subárbol desde `p`, quita sus rutas de `openPaths`, elimina los nodos del árbol en postorden y libera cada `File`. |
| `void trasladarPrefijoEnPaths(std::set<std::string> & paths,const std::string & prefixViejo,const std::string & prefixNuevo)` | Reemplaza en el conjunto de rutas el prefijo `prefixViejo` por `prefixNuevo` en cada ruta que cae bajo él. |
| `bool estaEnSubarbol(ArbolEnlazado<File * > * arbol,Carpeta * carpeta,Carpeta * objetivo)` | Devuelve `true` si `carpeta` es `objetivo` o uno de sus descendientes en el árbol, subiendo por los padres. |

## GUI/MenusGUI

Implementa el menú de inicio del editor con un esquema modelo-vista-presentador: `MenuModel` guarda el estado y la configuración sin depender de ImGui, `MenuView` dibuja las pantallas Principal, Opciones y Configurar proyecto, y `StartMenuPresenter` informa al resto del motor si el menú está abierto o debe cerrarse. `MenuGUI` es la fachada que ensambla las tres piezas, refresca la lista de proyectos desde disco y publica en el `EditorEventBus` cada cambio de configuración.

### [`GUI/MenusGUI/MenuGUI.h`](../../FunshiEngineGL/src/GUI/MenusGUI/MenuGUI.h)

#### `class MenuGUI`

Fachada del menú de inicio: posee el `MenuModel`, el `StartMenuPresenter` y la `MenuView`, y expone la interfaz que usa el bucle principal (consultar o pedir el cierre, renderizar, leer y escribir configuración y pedidos sobre proyectos). Traduce cada cambio del modelo en un evento del `EditorEventBus` y mantiene una caché de la lista de proyectos y de sus dimensiones basada en fechas de modificación.

| Función | Descripción |
|---|---|
| `MenuGUI(GLFWwindow * window)` | Construye el modelo, el presentador y la vista (que recibe la ventana GLFW para el botón Salir) y suscribe la fachada a los cambios del modelo para publicarlos con `publicarCambio`. |
| `bool ConsultarMenu() const` | Devuelve `true` si el menú está visible, según `StartMenuPresenter::MenuEstaActivo`. |
| `void SetMenuActivo(bool abierto)` | Abre el menú en la vista Principal si `abierto` es `true`; si es `false` y el menú está visible, lo cierra pasando el modelo a la vista `Ninguna`. |
| `void Renderizar()` | Dibuja la pantalla activa del menú delegando en `MenuView::printGUI`, que no dibuja nada si el menú no está visible. |
| `bool ConsultarCierre()` | Devuelve `true` una sola vez por cada pedido de cierre en espera (lo consume `StartMenuPresenter::DebeCerrar`, que además oculta el menú). |
| `void PedirCierre()` | Registra un pedido de cierre del menú en el presentador, que se consume con `ConsultarCierre`. |
| `float getSensibilidadCamara() const` | Devuelve la sensibilidad del giro de cámara con el mouse guardada en el modelo. |
| `void setSensibilidadCamara(float sensibilidad)` | Asigna la sensibilidad del giro de cámara en el modelo; si el valor es positivo se publica `SensibilidadCambio` en el bus. |
| `float getSensibilidadMovimientoCamara() const` | Devuelve el multiplicador de velocidad de movimiento (WASD) de la cámara del editor. |
| `void setSensibilidadMovimientoCamara(float sensibilidad)` | Asigna el multiplicador de movimiento de la cámara en el modelo; si es positivo se publica `SensibilidadMovimientoCambio`. |
| `float getVolumenMaestro() const` | Devuelve el volumen maestro de efectos de sonido (0 a 1). |
| `void setVolumenMaestro(float volumen)` | Asigna el volumen maestro en el modelo; si está en [0, 1] se publica `VolumenCambio`. |
| `float getEscalaInterfaz() const` | Devuelve la escala de la interfaz (0 significa automática según el monitor). |
| `void setEscalaInterfaz(float escala)` | Asigna la escala de la interfaz en el modelo; si es 0 o está entre 0.5 y 4 se publica `EscalaInterfazCambio`. |
| `const Apariencia & getApariencia() const` | Devuelve el perfil de apariencia del editor guardado en el modelo. |
| `void setApariencia(const Apariencia & valor)` | Asigna el perfil de apariencia en el modelo; si difiere del actual se publica `AparienciaCambio`. |
| `const MapaAtajosEditor & getAtajosEditor() const` | Devuelve el mapa de atajos del perfil global 3D. |
| `void setAtajosEditor(const MapaAtajosEditor & valor)` | Reemplaza el mapa de atajos del perfil global 3D; si cambia se publica `AtajosEditorCambio`. |
| `const GestorPerfilesAtajosEditor & getPerfilesAtajos() const` | Devuelve el gestor completo de perfiles de atajos del editor. |
| `void setPerfilesAtajos(const GestorPerfilesAtajosEditor & valor)` | Reemplaza el gestor de perfiles de atajos; si cambia se publica `AtajosEditorCambio`. |
| `void reiniciarConfiguracion()` | Restablece en el modelo idioma, sensibilidades, volumen, escala, apariencia y atajos a sus valores por defecto, lo que publica `ReiniciarConfiguracion`. |
| `const std::string & getNombreProyecto() const` | Devuelve el nombre del proyecto seleccionado en el menú. |
| `void setNombreProyecto(const std::string & nombre)` | Asigna el nombre del proyecto seleccionado en el modelo. |
| `const std::string & getProyectoARenombrar() const` | Devuelve el nombre original del proyecto con renombre en espera, o una cadena vacía si no hay. |
| `void setProyectoARenombrar(const std::string & nombre)` | Registra en el modelo el nombre original del proyecto a renombrar. |
| `void limpiarProyectoARenombrar()` | Descarta el pedido de renombre en espera. |
| `const std::string & getProyectoAEliminar() const` | Devuelve el nombre del proyecto con eliminación en espera, o una cadena vacía si no hay. |
| `void setProyectoAEliminar(const std::string & nombre)` | Registra en el modelo el proyecto cuya eliminación se confirmó. |
| `void limpiarProyectoAEliminar()` | Descarta el pedido de eliminación en espera. |
| `const std::string & getProyectoADesvincular() const` | Devuelve el nombre del proyecto que espera ser quitado del registro, o una cadena vacía si no hay. |
| `void setProyectoADesvincular(const std::string & nombre)` | Registra en el modelo el proyecto a quitar del registro sin borrar sus archivos. |
| `void limpiarProyectoADesvincular()` | Descarta el pedido de desvinculación en espera. |
| `const MenuModel::PedidoImportar & getImportacion() const` | Devuelve el pedido de importación de proyecto en espera (carpeta vacía si no hay). |
| `void limpiarImportacion()` | Descarta el pedido de importación en espera. |
| `void setResultadoImportacion(const MenuModel::ResultadoImportar & resultado)` | Guarda en el modelo el resultado de la última importación para que la vista lo muestre. |
| `MenuModel::SeccionConfig getSeccionConfig() const` | Devuelve la sección activa de la vista Configurar proyecto. |
| `void setSeccionConfig(MenuModel::SeccionConfig seccion)` | Cambia la sección activa de la vista Configurar proyecto. |
| `MenuModel::AccionProyecto getAccionProyecto() const` | Devuelve la intención de la última acción de proyecto del usuario (`Ninguna`, `Abrir` o `Crear`). |
| `void setAccionProyecto(MenuModel::AccionProyecto accion)` | Registra la intención de la última acción de proyecto. |
| `void limpiarAccionProyecto()` | Vuelve la intención de acción de proyecto a `Ninguna`. |
| `DimensionProyecto getDimensionProyecto() const` | Devuelve la dimensión (2D o 3D) elegida para el proyecto nuevo. |
| `void setDimensionProyecto(DimensionProyecto dimension)` | Asigna la dimensión elegida para el proyecto nuevo. |
| `const std::string & getUbicacionCrearProyecto() const` | Devuelve la carpeta padre elegida para crear el proyecto (vacía significa la carpeta de proyectos por defecto). |
| `void setUbicacionCrearProyecto(const std::string & ubicacion)` | Asigna la carpeta padre donde se creará el proyecto nuevo. |
| `void limpiarUbicacionCrearProyecto()` | Vacía la carpeta padre elegida para crear el proyecto. |
| `const std::string & getUltimoProyectoCreado() const` | Devuelve el nombre del proyecto creado en la sesión, que se prioriza en la lista de recientes. |
| `void setUltimoProyectoCreado(const std::string & nombre)` | Registra el nombre del proyecto creado en la sesión. |
| `void actualizarProyectos()` | Descubre los proyectos con `ProjectManager::descubrirProyectos`, obtiene la dimensión de cada uno (reusando la caché si la configuración no cambió) y calcula hasta 4 recientes. Guarda en el modelo nombres, rutas, dimensiones y recientes, y memoriza las fechas de modificación de la carpeta de proyectos y del registro. |
| `void refrescarProyectosSiCorresponde()` | Llama a `actualizarProyectos` si la lista no se cargó, está invalidada o cambió el último proyecto creado; si no, cada 2 segundos compara existencia y fecha de modificación de la carpeta de proyectos y de `proyectos.json`, y refresca solo si alguna cambió. |
| `void invalidarCacheProyectos()` | Marca la lista de proyectos como desactualizada para que el próximo `refrescarProyectosSiCorresponde` la vuelva a leer. |
| `const std::string & getIdioma() const` | Devuelve el código del idioma activo (por ejemplo `es`). |
| `void setIdioma(const std::string & valor)` | Asigna el idioma en el modelo (normalizado a su código), lo que publica `IdiomaCambio`. |
| `void setEditorEventBus(EditorEventBus * bus)` | Asigna el bus de eventos del editor (no propietario) donde se publican los cambios de configuración. |
| `void setIconosGUI(IconosGUI * iconos)` | Pasa a la vista el proveedor de iconos del editor; sin él las pantallas se dibujan sin imágenes. |
| `void publicarCambio(MenuModel::Campo campo)` | Convierte un campo modificado del modelo en el `EditorEvent` correspondiente (idioma, sensibilidades, volumen, escala, apariencia, atajos o reinicio) con su valor actual y lo publica en el bus. No hace nada sin bus ni para el campo `Nombre`. |

#### `struct MenuGUI::CacheDimensionProyecto`

Entrada de la caché de dimensiones de proyecto: ruta del archivo de configuración, si existía, su fecha de modificación y la dimensión leída.

### [`GUI/MenusGUI/MenuModel.h`](../../FunshiEngineGL/src/GUI/MenusGUI/MenuModel.h)

#### `class MenuModel`

Estado del menú de inicio sin dependencias de ImGui ni GLFW: vista y sección activas, datos del proyecto a crear o abrir, listas de proyectos con su ruta y dimensión, pedidos de renombre, eliminación, desvinculación e importación, y la configuración global (idioma, sensibilidades, volumen, escala, apariencia y atajos). Notifica cada cambio de configuración a un único observador mediante `setOnCampoCambio`.

| Función | Descripción |
|---|---|
| `void mostrarMenu()` | Pone la vista en `Principal`, abriendo el menú. |
| `void iniciarEstudio()` | Pone la vista en `Ninguna`, cerrando el menú para pasar al editor. |
| `void abrirOpciones()` | Pone la vista en `Opciones`. |
| `void abrirConfigProyecto()` | Pone la vista en `ConfigProyecto`. |
| `void volver()` | Desde `Opciones` o `ConfigProyecto` vuelve a `Principal`; al salir de `ConfigProyecto` restablece la sección a `CrearProyecto`. En otras vistas no hace nada. |
| `bool estaVisible() const` | Devuelve `true` si la vista activa no es `Ninguna`. |
| `Vista getVista() const` | Devuelve la vista activa del menú. |
| `SeccionConfig getSeccionConfig() const` | Devuelve la sección activa de Configurar proyecto. |
| `void setSeccionConfig(SeccionConfig seccion)` | Asigna la sección activa de Configurar proyecto. |
| `AccionProyecto getAccionProyecto() const` | Devuelve la intención de acción de proyecto registrada. |
| `void setAccionProyecto(AccionProyecto accion)` | Registra la intención de acción de proyecto. |
| `void limpiarAccionProyecto()` | Vuelve la intención de acción de proyecto a `Ninguna`. |
| `DimensionProyecto getDimensionProyecto() const` | Devuelve la dimensión elegida para el proyecto nuevo (3D por defecto). |
| `void setDimensionProyecto(DimensionProyecto dimension)` | Asigna la dimensión del proyecto nuevo. |
| `const std::string & getUbicacionCrearProyecto() const` | Devuelve la carpeta padre elegida para crear el proyecto. |
| `void setUbicacionCrearProyecto(const std::string & ubicacion)` | Asigna la carpeta padre donde crear el proyecto. |
| `void limpiarUbicacionCrearProyecto()` | Vacía la carpeta padre elegida para crear el proyecto. |
| `const std::string & getNombreProyecto() const` | Devuelve el nombre del proyecto seleccionado ("Nuevo Proyecto" por defecto). |
| `void setNombreProyecto(const std::string & nombre)` | Asigna el nombre del proyecto seleccionado y notifica al observador con `Campo::Nombre`. |
| `const std::vector<std::string> & getProyectosDisponibles() const` | Devuelve la lista de nombres de proyectos disponibles. |
| `void setProyectosDisponibles(const std::vector<std::string> & proyectos)` | Reemplaza la lista de proyectos disponibles. |
| `const std::vector<std::string> & getProyectosRecientes() const` | Devuelve la lista de proyectos abiertos recientemente. |
| `void setProyectosRecientes(const std::vector<std::string> & proyectos)` | Reemplaza la lista de proyectos recientes. |
| `const std::string & getUltimoProyectoCreado() const` | Devuelve el nombre del último proyecto creado en la sesión. |
| `void setUltimoProyectoCreado(const std::string & nombre)` | Registra el nombre del último proyecto creado en la sesión. |
| `bool existeProyecto(const std::string & nombre) const` | Devuelve `true` si el nombre figura en la lista de proyectos disponibles; en Windows compara sin distinguir mayúsculas y en otros sistemas de forma exacta. Un nombre vacío devuelve `false`. |
| `const std::string & getProyectoARenombrar() const` | Devuelve el nombre original del proyecto con renombre en espera. |
| `void setProyectoARenombrar(const std::string & nombre)` | Registra el nombre original del proyecto a renombrar. |
| `void limpiarProyectoARenombrar()` | Vacía el pedido de renombre. |
| `const std::string & getProyectoAEliminar() const` | Devuelve el nombre del proyecto con eliminación en espera. |
| `void setProyectoAEliminar(const std::string & nombre)` | Registra el proyecto a eliminar. |
| `void limpiarProyectoAEliminar()` | Vacía el pedido de eliminación. |
| `const std::string & getProyectoADesvincular() const` | Devuelve el nombre del proyecto que espera ser quitado del registro. |
| `void setProyectoADesvincular(const std::string & nombre)` | Registra el proyecto a quitar del registro sin borrar sus archivos. |
| `void limpiarProyectoADesvincular()` | Vacía el pedido de desvinculación. |
| `const PedidoImportar & getImportacion() const` | Devuelve el pedido de importación en espera. |
| `void pedirImportacion(const std::string & carpeta,const std::string & nombre,bool copiar=false,const std::string & destinoPadre=std::string ())` | Registra un pedido de importación con carpeta, nombre, modo copia o vínculo y destino, y borra el resultado de la importación anterior. |
| `void limpiarImportacion()` | Vacía el pedido de importación. |
| `const ResultadoImportar & getResultadoImportacion() const` | Devuelve el resultado de la última importación. |
| `void setResultadoImportacion(const ResultadoImportar & resultado)` | Guarda el resultado de la última importación. |
| `const std::string & getIdioma() const` | Devuelve el código del idioma activo. |
| `void setIdioma(const std::string & valor)` | Asigna el idioma normalizándolo con `Localizacion::normalizarIdioma` (acepta códigos o nombres completos) y notifica `Campo::Idioma`. |
| `const std::vector<std::string> & getIdiomas() const` | Devuelve los códigos de todos los idiomas de `Localizacion`, en orden, calculados una sola vez en un vector estático. |
| `const char * traducir(Localizacion::Texto texto) const` | Devuelve el texto indicado en el idioma activo, resuelto por `Localizacion::texto`. |
| `float getSensibilidadCamara() const` | Devuelve la sensibilidad del giro de cámara con el mouse (0.15 por defecto). |
| `void setSensibilidadCamara(float sensibilidad)` | Asigna la sensibilidad del giro de cámara y notifica `Campo::SensibilidadCamara`; ignora valores menores o iguales a 0. |
| `float getSensibilidadMovimientoCamara() const` | Devuelve el multiplicador de movimiento de la cámara del editor (1 por defecto). |
| `void setSensibilidadMovimientoCamara(float sensibilidad)` | Asigna el multiplicador de movimiento de la cámara y notifica `Campo::SensibilidadMovimientoCamara`; ignora valores menores o iguales a 0. |
| `float getVolumenMaestro() const` | Devuelve el volumen maestro de efectos (1 por defecto). |
| `void setVolumenMaestro(float volumen)` | Asigna el volumen maestro y notifica `Campo::VolumenMaestro`; ignora valores fuera de [0, 1]. |
| `float getEscalaInterfaz() const` | Devuelve la escala de la interfaz (0 = automática). |
| `void setEscalaInterfaz(float escala)` | Asigna la escala de la interfaz y notifica `Campo::EscalaInterfaz`; solo acepta 0 o valores entre 0.5 y 4. |
| `const Apariencia & getApariencia() const` | Devuelve el perfil de apariencia del editor. |
| `void setApariencia(const Apariencia & valor)` | Reemplaza el perfil de apariencia y notifica `Campo::Apariencia`; si el valor es igual al actual no hace nada. |
| `const MapaAtajosEditor & getAtajosEditor() const` | Devuelve el mapa de atajos del perfil global 3D del gestor de perfiles. |
| `void setAtajosEditor(const MapaAtajosEditor & valor)` | Reemplaza el mapa de atajos global 3D y notifica `Campo::AtajosEditor`; no hace nada si no cambia. |
| `const GestorPerfilesAtajosEditor & getPerfilesAtajos() const` | Devuelve el gestor de perfiles de atajos. |
| `void setPerfilesAtajos(const GestorPerfilesAtajosEditor & valor)` | Reemplaza el gestor de perfiles de atajos y notifica `Campo::AtajosEditor`; no hace nada si no cambia. |
| `void setDimensionesProyectos(std::map<std::string,DimensionProyecto> dims)` | Reemplaza el mapa nombre de proyecto a dimensión. |
| `DimensionProyecto getDimensionDeProyecto(const std::string & nombre) const` | Devuelve la dimensión conocida del proyecto; si no figura y es el proyecto seleccionado devuelve la dimensión elegida, y en otro caso 3D. |
| `void setRutasProyectos(std::map<std::string,std::string> rutas)` | Reemplaza el mapa nombre de proyecto a ruta en disco. |
| `const std::string & getRutaDeProyecto(const std::string & nombre) const` | Devuelve la ruta del proyecto indicado, o una cadena vacía si no se conoce. |
| `void restablecerConfiguracion()` | Restablece idioma base, sensibilidades, volumen, escala, apariencia y perfiles de atajos a sus valores por defecto, conservando el nombre del proyecto, y notifica `Campo::Reiniciar`. |
| `void setOnCampoCambio(OnCampoCambio cb)` | Registra la función que se invoca con el `Campo` modificado en cada cambio notificado; reemplaza al observador anterior. |

#### `enum MenuModel::Vista`

Pantalla activa del menú: `Principal`, `Opciones`, `ConfigProyecto` o `Ninguna` (menú cerrado).

#### `enum MenuModel::SeccionConfig`

Sección activa de la vista Configurar proyecto: `CrearProyecto`, `Proyectos` o `Importar`.

#### `enum MenuModel::AccionProyecto`

Intención de la última acción de proyecto del usuario: `Ninguna`, `Abrir` o `Crear`; solo condiciona la redacción de los mensajes del gestor de proyectos.

#### `struct MenuModel::PedidoImportar`

Pedido de importación de proyecto: carpeta de origen, nombre, si se copia (`copiar`) o se vincula en su ubicación, y carpeta padre de destino para la copia. Una carpeta vacía indica que no hay pedido.

#### `struct MenuModel::ResultadoImportar`

Resultado de la última importación: si hay resultado, si tuvo éxito, el texto localizado a mostrar (con `%s` para el nombre) y el nombre del proyecto.

#### `enum MenuModel::Campo`

Campo del modelo que cambió, usado en la notificación al observador: `Nombre`, `Idioma`, `SensibilidadCamara`, `SensibilidadMovimientoCamara`, `Apariencia`, `VolumenMaestro`, `EscalaInterfaz`, `AtajosEditor` o `Reiniciar`.

### [`GUI/MenusGUI/MenuView.h`](../../FunshiEngineGL/src/GUI/MenusGUI/MenuView.h)

#### `class MenuView`

Vista ImGui a pantalla completa del menú de inicio, derivada de `GeneralUserInterface`. Dibuja según la vista activa del `MenuModel` la tarjeta principal, la ventana de Opciones (idioma, audio, apariencia, controles, atajos y toolchains) y Configurar proyecto (crear, listar e importar proyectos), y traslada las acciones del usuario al modelo o al presentador; guarda solo estado de diálogos y búferes de texto.

| Función | Descripción |
|---|---|
| `void elegirOrigenImportar(const std::string & ruta)` | Analiza una vez la carpeta o archivo elegido con `ImportarProyecto::analizarParaRegistro`, lo guarda como origen de importación y precarga su nombre en el búfer. Ignora rutas vacías (diálogo cancelado). |
| `ImTextureID icono(const char * ruta) const` | Devuelve la textura del icono `GUI-Image/<ruta>` desde `IconosGUI`, o `ImTextureID_Invalid` si no hay proveedor de iconos. |
| `const std::string & fechaModificacion(const std::string & proyecto)` | Devuelve la fecha más reciente de modificación entre la escena guardada y la configuración del proyecto, con formato `dd/mm/aaaa hh:mm`, o vacía si ninguno existe. Calcula el valor una vez por proyecto y lo reusa mientras no cambie. |
| `void renderizarPrincipal()` | Dibuja la tarjeta centrada del menú principal: logo y versión, la caja del proyecto actual (tipo, fecha y botón Iniciar estudio, deshabilitado sin proyecto) y las filas Configurar proyecto, Opciones y Salir; Salir marca el cierre de la ventana GLFW. |
| `void renderizarOpciones()` | Dibuja la ventana de Opciones: selector de idioma y pestañas Audio, Apariencia (escala, radio de grilla, tema, acento, cielo y colores), Controles, Atajos (perfiles, asociación por proyecto, búsqueda y captura de teclas) y Proyectos. Aplica cada cambio al modelo y ofrece Volver y Restablecer configuración con confirmación modal. |
| `bool renderizarColoresApariencia(Apariencia & ap)` | Dibuja las secciones plegables de colores de interfaz, de estado y de vista, con aviso de contraste, y la gestión de temas guardados (guardar, aplicar, eliminar, exportar e importar). Modifica `ap` y devuelve `true` si cambió algo. |
| `void renderizarPestanaProyectosOpciones()` | Dibuja la pestaña de toolchains: carpeta gestionada, espacio libre en disco, tarjetas de los sistemas de exportación y de pruebas, dispositivos Android, botones para lanzar el emulador y scrcpy, y el progreso y log de las descargas. Vuelve a escanear el estado al iniciar o cuando termina una descarga. La lista de dispositivos de `adb` se pide con `ConsultaDispositivosAdb` y se muestra en el cuadro en que llega; hasta el primer resultado indica que está consultando. |
| `void renderizarConfigProyecto()` | Dibuja la vista Configurar proyecto: a la izquierda la lista de secciones (Crear, Proyectos con su cantidad, Importar) y el botón Volver, a la derecha la sección activa, y luego los modales de renombre y eliminación. |
| `void renderizarSeccionCrearProyecto()` | Dibuja la sección Crear proyecto: tarjetas para elegir 2D o 3D, campos de nombre y ubicación con selector de carpeta, validación (nombre válido y único, ubicación no vacía y carpeta libre) y el botón que registra ubicación, nombre e intención `Crear` en el modelo; debajo lista los proyectos recientes. |
| `void renderizarSeccionProyectos()` | Dibuja la lista completa de proyectos disponibles con `renderizarListaProyectos`. |
| `void renderizarListaProyectos(const std::vector<std::string> & proyectos,Localizacion::Texto titulo,Localizacion::Texto textoVacio,const char * idCaja,bool hastaAbajo)` | Dibuja una caja con la lista de proyectos (o el texto vacío): un clic los selecciona con intención `Abrir`, el doble clic además pide cerrar el menú y el menú contextual permite abrir, renombrar, quitar de la lista o eliminar. |
| `void renderizarModalesProyectos()` | Abre y dibuja los modales de renombrar y eliminar proyecto; al confirmar registra en el modelo el renombre (nombre original y nuevo) o la eliminación. |
| `void renderizarSeccionImportar()` | Dibuja la caja de la sección Importar proyecto y su contenido. |
| `void renderizarContenidoImportar()` | Dibuja la importación: botones para elegir carpeta o archivo `.fnep`, el resultado anterior, el análisis del origen, el modo vincular o copiar, nombre y ubicación con validación, y el botón que registra el pedido en el modelo. |
| `MenuView(MenuModel * model,StartMenuPresenter * presenter,GLFWwindow * window)` | Construye la ventana ImGui "Menu" sin barra de título, fija y sin docking, guardando punteros no propietarios al modelo, al presentador y a la ventana GLFW. |
| `void setIconosGUI(IconosGUI * iconos)` | Asigna el proveedor de iconos (no propietario) usado por las pantallas. |
| `void initGUI() override` | Abre la ventana a pantalla completa con un fondo derivado del tema activo y apila una fuente 1.3 veces más grande que la del editor. |
| `void contentGUI() override` | Dibuja la pantalla correspondiente a la vista activa del modelo (Principal, Opciones o Configurar proyecto). |
| `void endGUI() override` | Desapila la fuente, cierra la ventana ImGui y desapila el estilo de redondeo. |
| `void printGUI() override` | Si el modelo está visible, ejecuta `initGUI`, `contentGUI` y `endGUI`; si no, no dibuja nada. |

### [`GUI/MenusGUI/MenuViewDetalle.h`](../../FunshiEngineGL/src/GUI/MenusGUI/MenuViewDetalle.h)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::string etiqueta(const MenuModel * model,Texto texto)` | Devuelve el texto traducido seguido de `##` y el nombre interno del texto, de modo que el ID de ImGui del widget no cambie al cambiar de idioma. |

### [`GUI/MenusGUI/MenuViewOpciones.cpp`](../../FunshiEngineGL/src/GUI/MenusGUI/MenuViewOpciones.cpp)

#### `struct MenuView::renderizarOpciones::MapaImGuiTecla`

Par local de `renderizarOpciones` que asocia una `ImGuiKey` con el nombre de tecla usado en los atajos; forma la tabla de teclas que se pueden capturar.

### [`GUI/MenusGUI/MenuViewOpcionesColores.cpp`](../../FunshiEngineGL/src/GUI/MenusGUI/MenuViewOpcionesColores.cpp)

#### `struct (anónimo)::FilaRol`

Descripción de una fila de color de interfaz: rol del tema, color de ImGui asociado, texto del rótulo y si admite transparencia.

#### `struct (anónimo)::EstadoTemas`

Estado persistente entre cuadros de la sección de temas guardados: búferes de nombre y ruta, último mensaje, si es de error y la lista de temas cargada.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool filaColor(const MenuModel * model,const char * id,Texto rotulo,ColorOpcional & c,const ImVec4 & vigente,Texto sinPersonalizar,bool conAlfa)` | Dibuja la fila de un color opcional: rótulo, indicación de que sigue al tema, selector (que parte del color vigente) y botón Restablecer si está personalizado. Devuelve `true` si el color cambió. |
| `void avisoContraste(ImGuiCol texto)` | Muestra un aviso si el contraste entre el color de texto indicado y el fondo de ventana es menor que el mínimo de `AparienciaUtil`. |
| `ImVec4 aVec(const float c[3])` | Convierte un color RGB de tres componentes en un `ImVec4` opaco. |
| `EstadoTemas & estadoTemas()` | Devuelve la instancia estática única de `EstadoTemas`. |

### [`GUI/MenusGUI/MenuViewProyectos.cpp`](../../FunshiEngineGL/src/GUI/MenusGUI/MenuViewProyectos.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool filaLista(const char * id,ImTextureID icono,const char * texto,const char * extra,bool elegida,bool habilitada=true)` | Dibuja una fila seleccionable con icono, texto y un dato secundario a la derecha; devuelve `true` si se hizo clic y está habilitada. |
| `ImU32 conAlfa(ImVec4 c,float alfa)` | Devuelve el color con la transparencia reemplazada por `alfa`, convertido a `ImU32`. |
| `ImU32 mezclar(const ImVec4 & a,const ImVec4 & b,float t,float alfa=1.0f)` | Interpola linealmente entre dos colores según `t` y devuelve el resultado con la transparencia `alfa` como `ImU32`. |
| `void dibujarEscena2D(bool elegida)` | Dibuja en la mitad superior del último ítem una ilustración de escena 2D (plataformas, personaje, coleccionable y ejes X/Y), resaltada si la tarjeta está elegida. |
| `void dibujarEscena3D(bool elegida)` | Dibuja en la mitad superior del último ítem una ilustración de escena 3D (grilla en perspectiva, montañas, bloque, personaje con sombra y ejes X/Y/Z), resaltada si la tarjeta está elegida. |

### [`GUI/MenusGUI/MenuViewProyectosOpciones.cpp`](../../FunshiEngineGL/src/GUI/MenusGUI/MenuViewProyectosOpciones.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `ImVec4 colorEstadoToolchain(EstadoToolchain e)` | Devuelve el color asociado al estado de un toolchain: éxito para `Listo`, ámbar para `Incompleto` y error para `NoInstalado`. |
| `void dibujarTarjetaToolchain(const EstadoSistemaToolchain & st,GestorToolchains & gestor,const GestorToolchains::EstadoTarea & tareaPropia,std::uint64_t espacioLibreMB,std::uint64_t espacioReservadoMB,bool espacioConocido,bool & pedirReescaneo,int & logAbiertoId,std::string & contenidoLogAbierto)` | Dibuja la tarjeta de un toolchain: título, estado, descripción y licencia, rutas y componentes, botones para instalar, actualizar, verificar o cancelar su descarga, barra de progreso y visor del log con acciones de recargar, limpiar y copiar. |

### [`GUI/MenusGUI/StartMenuPresenter.h`](../../FunshiEngineGL/src/GUI/MenusGUI/StartMenuPresenter.h)

#### `class StartMenuPresenter`

Intermediario entre `MenuModel` y el resto del motor: responde si el menú está abierto, gestiona un pedido de cierre de consumo único y sincroniza el nombre del proyecto desde fuera. No dibuja nada.

| Función | Descripción |
|---|---|
| `explicit StartMenuPresenter(MenuModel * modelo)` | Guarda el puntero no propietario al modelo, sin pedido de cierre en espera. |
| `bool MenuEstaActivo() const` | Devuelve `true` si el modelo está visible. |
| `void PedirCierre()` | Marca un pedido de cierre del menú. |
| `bool DebeCerrar()` | Si hay un pedido de cierre lo consume, cierra el menú en el modelo si estaba visible y devuelve `true`; si no hay pedido devuelve `false`. |
| `void NotificarNombreProyecto(const std::string & nombre)` | Asigna en el modelo el nombre de proyecto recibido desde fuera del menú. |
| `const MenuModel * GetModel() const` | Devuelve un puntero constante al modelo. |

### [`GUI/MenusGUI/TextosImportar.h`](../../FunshiEngineGL/src/GUI/MenusGUI/TextosImportar.h)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline Localizacion::Texto textoProblemaImportar(ImportarProyecto::Problema problema)` | Devuelve el `Localizacion::Texto` que explica cada `ImportarProyecto::Problema` (inexistente, no es proyecto, ya está en proyectos, nombre inválido o repetido, error de copia); `Ninguno` da el texto de proyecto importado. |

## GUI/ModsGUI

Ventanas del editor que alojan los paneles registrados por los mods cargados. El motor crea y abre cada ventana y dentro invoca el callback de dibujo que el mod entregó, manteniendo la colección sincronizada con `RegistroPanelesMods`.

### [`GUI/ModsGUI/PanelModInterface.h`](../../FunshiEngineGL/src/GUI/ModsGUI/PanelModInterface.h)

#### `class PanelModInterface`

Ventana del editor, derivada de `GeneralUserInterface`, que envuelve un panel registrado por un mod. El motor abre la ventana con el título visible y una clave única de persistencia, y dentro invoca el callback de dibujo del mod.

| Función | Descripción |
|---|---|
| `PanelModInterface(const std::string & nombreVentana,const std::string & titulo)` | Construye el envoltorio con la clave de ventana `nombreVentana` (usada como ID de ImGui y de persistencia) y el título visible, inicialmente cerrado. |
| `void printGUI() override` | Busca el panel en `RegistroPanelesMods`, toma de allí su estado abierto, abre la ventana ImGui `titulo##clave` con el estilo del editor, dibuja el contenido y devuelve al registro el estado resultante (por ejemplo, si se cerró con la X). No hace nada si el panel no está registrado. |
| `void contentGUI() override` | Arma un `ContextoMod` con el contexto de ImGui del motor, el área disponible y el delta de tiempo, marca al mod dueño como mod en ejecución en el registro e invoca su callback de dibujo, restaurando luego el mod en ejecución anterior. |
| `const std::string & getTitulo() const` | Devuelve el título visible de la ventana del panel. |

### [`GUI/ModsGUI/PanelesModsInterface.h`](../../FunshiEngineGL/src/GUI/ModsGUI/PanelesModsInterface.h)

#### `class PanelesModsInterface`

Colección de ventanas `PanelModInterface` para los paneles registrados por los mods. Se sincroniza cada frame con `RegistroPanelesMods`, creando envoltorios para paneles nuevos y eliminando los de mods descargados.

| Función | Descripción |
|---|---|
| `PanelesModsInterface()` | Construye la colección y la sincroniza de inmediato con el registro de paneles. |
| `void printGUI()` | Sincroniza la colección con el registro y dibuja cada panel. |
| `std::vector<std::pair<std::string,std::string>> etiquetas() const` | Devuelve, para el menú de ventanas, los pares (clave de ventana, título visible) de todos los paneles registrados. |
| `bool mismasEtiquetas(const std::vector<std::pair<std::string,std::string>> & etiquetas) const` | Devuelve `true` si `etiquetas` tiene los mismos pares (clave de ventana, título visible), en el mismo orden, que los paneles registrados, sin armar la lista. |
| `void sincronizar()` | Elimina los envoltorios cuyo panel no está en `RegistroPanelesMods` y crea un `PanelModInterface` para cada panel registrado que todavía no tenga uno. |

## GUI/Navegacion

Ayudas visuales de navegación de la vista del editor. Dibuja con ImGui la información de la cámara que produce el módulo de entrada, como el radio de órbita mientras el usuario orbita con el editor oculto.

### [`GUI/Navegacion/SidebarOrbitaGUI.h`](../../FunshiEngineGL/src/GUI/Navegacion/SidebarOrbitaGUI.h)

#### `class SidebarOrbitaGUI`

Superposición ImGui que muestra el radio actual de la órbita de la cámara como una barra vertical rellena con sus valores mínimo y máximo. Lee un `EstadoOrbita` producido por el módulo de entrada y no guarda estado propio.

| Función | Descripción |
|---|---|
| `void dibujar(const EstadoOrbita & estado)` | Si la órbita está activa, dibuja en la esquina superior izquierda una ventana ImGui sin decoración con el título localizado, una barra vertical rellenada según `progreso` y el radio actual con los límites mínimo y máximo. Sin órbita activa no dibuja nada. |
| `static float progreso(float radio,float radioMinimo,float radioMaximo)` | Devuelve la posición normalizada de `radio` entre `radioMinimo` y `radioMaximo`, acotada a [0, 1]; devuelve 0 si el rango es nulo o invertido. |

## GUI/ObjetosGUI

Inspector del editor y paneles de edición de cada tipo de componente. `SettingsObjectInterface` muestra el objeto seleccionado con sus componentes en cajas plegables, y cada derivado de `SettingsComponent` dibuja con ImGui los campos de su componente y aplica los cambios mediante comandos que se pueden deshacer; incluye selectores de archivos del proyecto, edición múltiple y herramientas de pintado para terreno y tilemap.

### [`GUI/ObjetosGUI/Animador2D/SettingsAnimador2D.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Animador2D/SettingsAnimador2D.h)

#### `class SettingsAnimador2D`

Panel del Inspector para `Animador2D`: vincula el diagrama de estados `.animgraph.json`, muestra el estado actual o el error de carga y publica un evento para abrir el objeto en la pestaña Animaciones. Requiere un `SpriteRenderer` en el objeto.

| Función | Descripción |
|---|---|
| `explicit SettingsAnimador2D(GameObject * objeto)` | Construye el panel para el objeto indicado y registra `Animador2D` como tipo de componente editado. |
| `void showDataComponent() override` | Si el objeto tiene `SpriteRenderer`, dibuja el campo del diagrama de estados (guardado relativo a la raíz de assets, aplicando el frame actual y marcando el objeto como modificado), el estado actual o el error del grafo, y un botón que publica `AbrirEnAnimaciones` en el bus del editor; sin `SpriteRenderer` solo muestra un aviso. |
| `Component * getComponent() override` | Devuelve el componente `Animador2D` que edita el panel: el fijado por el Inspector o, si no hay, el primero de ese tipo del objeto. |

### [`GUI/ObjetosGUI/Animador2D/SettingsAnimador2D.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Animador2D/SettingsAnimador2D.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool esGrafoJson(const std::string & ruta)` | Devuelve `true` si la ruta no está vacía y su extensión es `.json`, sin distinguir mayúsculas. |

### [`GUI/ObjetosGUI/ArrastreComponente.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/ArrastreComponente.h)

#### `struct ArrastreComponente::Payload`

Carga útil de ImGui (`COMPONENT_DRAG`) para arrastrar un componente desde el Inspector: el panel de origen (para reordenar dentro del Inspector), el id del objeto de origen, el componente (para clonarlo sobre otro objeto de la jerarquía) y el nombre visible.

### [`GUI/ObjetosGUI/Audio/SettingsAudioSource.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Audio/SettingsAudioSource.h)

#### `class SettingsAudioSource`

Panel del Inspector para `AudioSource`: archivo de audio asignable por arrastre o selector, volumen, sonido espacial, bucle, reproducción automática y botones de reproducir y detener que usan el `AudioEngine` inyectado.

| Función | Descripción |
|---|---|
| `void asignarClip(const std::string & ruta)` | Asigna la ruta de audio al componente mediante un comando deshacible; ignora la ruta si es igual a la actual o si no es un formato de audio (wav, ogg, mp3, flac), informándolo en `stderr`. Una ruta vacía quita el audio. |
| `explicit SettingsAudioSource(GameObject * gameObject)` | Construye el panel para el objeto indicado y registra `AudioSource` como tipo de componente editado. |
| `void setAudioEngine(AudioEngine * motor)` | Asigna el motor de audio usado para previsualizar la reproducción. |
| `void showDataComponent() override` | Dibuja el campo del archivo de audio (con soltado y selector del proyecto), volumen, casillas de espacial, bucle y reproducción automática, el botón Reproducir/Detener y otro que detiene todos los sonidos del motor; comparte el motor del Inspector con el componente si no tiene uno y deshabilita los botones sin motor. |
| `Component * getComponent() override` | Devuelve el componente `AudioSource` que edita el panel: el fijado por el Inspector o, si no hay, el primero de ese tipo del objeto. |

### [`GUI/ObjetosGUI/Audio/SettingsMusica.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Audio/SettingsMusica.h)

#### `class SettingsMusica`

Panel del Inspector para `Musica`: lista ordenada de pistas con controles para subir, bajar y quitar, campo para agregar pistas, volumen, duración del fundido, repetición de la lista, reproducción automática y botones de reproducir y detener.

| Función | Descripción |
|---|---|
| `explicit SettingsMusica(GameObject * gameObject)` | Construye el panel para el objeto indicado y registra `Musica` como tipo de componente editado. |
| `void setAudioEngine(AudioEngine * motor)` | Asigna el motor de audio usado para habilitar los botones de reproducción. |
| `void showDataComponent() override` | Dibuja cada pista con número, icono y nombre y sus botones de mover y quitar, el campo para agregar una pista (solo formatos de audio, por soltado o selector), volumen, fundido, repetición y reproducción automática, y los botones Reproducir y Detener, deshabilitados sin motor o sin pistas. |
| `Component * getComponent() override` | Devuelve el componente `Musica` que edita el panel: el fijado por el Inspector o, si no hay, el primero de ese tipo del objeto. |

### [`GUI/ObjetosGUI/Audio/SettingsMusica.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Audio/SettingsMusica.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::string nombreArchivo(const std::string & ruta)` | Devuelve la parte de `ruta` que sigue al último separador `/` o `\`, o la ruta entera si no tiene separadores. |

### [`GUI/ObjetosGUI/CambioPanel.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/CambioPanel.h)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `void ejecutar(EditorController * editor,std::string descripcion,std::function<void ()> hacer,std::function<void ()> deshacer)` | Ejecuta un cambio de panel como comando deshacible en el `GestorComandos` del editor; si no hay editor ni gestor, solo aplica `hacer`. |
| `std::function<Component * ()> localizador(EditorController * editor,GameObject * objeto,Component * componente,std::function<Component * (GameObject *)> tipoDe)` | Devuelve una función que, al invocarse, vuelve a buscar el objeto por su id en la escena del editor y devuelve el mismo componente si sigue en él o, si no, el que devuelva `tipoDe`; devuelve `nullptr` si el objeto no existe en la escena. |

### [`GUI/ObjetosGUI/CambioPanel.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/CambioPanel.cpp)

#### `class CambioPanel::(anónimo)::ComandoFuncion`

Implementación de `IComando` que ejecuta y deshace mediante dos funciones arbitrarias y devuelve una descripción fija; la usa `CambioPanel::ejecutar`.

| Función | Descripción |
|---|---|
| `ComandoFuncion(std::string descripcion,std::function<void ()> hacer,std::function<void ()> deshacer)` | Construye el comando con su descripción y las funciones de hacer y deshacer. |
| `void ejecutar() override` | Invoca la función de hacer, si existe. |
| `void deshacer() override` | Invoca la función de deshacer, si existe. |
| `std::string descripcion() const override` | Devuelve la descripción del comando. |

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool tieneComponente(GameObject * objeto,Component * componente)` | Devuelve `true` si el componente está en la lista de componentes del objeto. |

### [`GUI/ObjetosGUI/Camera/SettingsCamera.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Camera/SettingsCamera.h)

#### `class SettingsCamera`

Panel del Inspector para `CameraComponent`: proyección, zoom ortográfico, campo de visión, planos de recorte, parámetros de primer plano (viewmodel), velocidad y vista previa. En proyectos 2D oculta la proyección y los campos de perspectiva.

| Función | Descripción |
|---|---|
| `explicit SettingsCamera(GameObject * gameObject)` | Construye el panel para el objeto indicado y registra `CameraComponent` como tipo de componente editado. |
| `void setDimension(DimensionProyecto dimension)` | Fija la dimensión del proyecto, que determina si se ocultan los campos de perspectiva. |
| `void showDataComponent() override` | Dibuja los campos de la cámara: en 3D, proyección, campo de visión y plano cercano y FOV de primer plano; el zoom ortográfico si la proyección es ortográfica; planos cercano y lejano, velocidad y casilla de vista previa. |
| `Component * getComponent() override` | Devuelve el componente `CameraComponent` que edita el panel: el fijado por el Inspector o, si no hay, el primero de ese tipo del objeto. |

### [`GUI/ObjetosGUI/Colliders/SettingsColliderCapsula.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Colliders/SettingsColliderCapsula.h)

#### `class SettingsColliderCapsula`

Panel del Inspector para `CapsuleCollider`: controles visuales del collider, radio, altura y eje de la cápsula con historial de deshacer, y el panel de su transformación local.

| Función | Descripción |
|---|---|
| `explicit SettingsColliderCapsula(GameObject * objeto)` | Construye el panel tomando el primer `CapsuleCollider` del objeto y crea un `SettingsTransform` para la transformación local del collider. |
| `~SettingsColliderCapsula()` | Libera el `SettingsTransform` interno del panel. |
| `void setEditor(EditorController * editor)` | Asigna el `EditorController` usado para reconstruir el cuerpo rígido del objeto. |
| `void showDataComponent() override` | Dibuja los controles visuales del collider y los campos de radio y altura, que actualizan la cápsula en vivo y registran un único comando al soltar, y el selector de eje, que registra el cambio de inmediato; debajo muestra su transformación local. |
| `void alFijarObjetivo() override` | Si el componente objetivo fijado es un `CapsuleCollider`, lo toma como collider editado por el panel. |
| `Component * getComponent() override` | Devuelve el `CapsuleCollider` que edita el panel. |
| `Forma formaActual() const` | Devuelve la forma actual (radio, altura y eje) de la cápsula editada. |
| `void fijarAhora(const Forma & forma)` | Aplica la forma a la cápsula y reconstruye su colisión sin registrar historial. |
| `void registrar(const Forma & nueva,const Forma & anterior)` | Ejecuta como comando deshacible el paso de la forma `anterior` a `nueva`, relocalizando la cápsula al aplicar y reconstruyendo su colisión. |

#### `struct SettingsColliderCapsula::Forma`

Forma completa de la cápsula (radio, altura y eje) que se aplica, deshace y rehace como una unidad.

| Función | Descripción |
|---|---|
| `bool operator ==(const Forma & o) const` | Devuelve `true` si radio, altura y eje coinciden. |
| `bool operator !=(const Forma & o) const` | Devuelve `true` si las formas difieren en radio, altura o eje. |

### [`GUI/ObjetosGUI/Colliders/SettingsColliderCapsula.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Colliders/SettingsColliderCapsula.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `void reconstruir(EditorController * ed,CapsuleCollider * c)` | Reconstruye la colisión de la cápsula: si hay editor y el dueño tiene `RigidBody`, recrea el cuerpo con `refreshRigidBody`; si no, invalida la forma de colisión. |
| `void aplicarForma(CapsuleCollider * c,const SettingsColliderCapsula::Forma & f)` | Asigna a la cápsula el radio, la altura y el eje de la forma. |

### [`GUI/ObjetosGUI/Colliders/SettingsColliderCubo.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Colliders/SettingsColliderCubo.h)

#### `class SettingsColliderCubo`

Panel del Inspector para `CubeCollider`: controles visuales del collider, radio con historial de deshacer y el panel de su transformación local.

| Función | Descripción |
|---|---|
| `void aplicarRadio(float nuevo,float anterior)` | Registra como comando deshacible el cambio de radio del `CubeCollider` de `anterior` a `nuevo`, reconstruyendo el cuerpo rígido del objeto con el editor o, sin editor, invalidando la forma de colisión.  |
| `explicit SettingsColliderCubo(GameObject * objeto)` | Construye el panel tomando el primer `CubeCollider` del objeto y crea un `SettingsTransform` para la transformación local del collider. |
| `~SettingsColliderCubo()` | Libera el `SettingsTransform` interno del panel. |
| `void setEditor(EditorController * editor)` | Asigna el `EditorController` usado para reconstruir el cuerpo rígido del objeto. |
| `void showDataComponent() override` | Dibuja los controles visuales del collider y el campo de radio, que actualiza el `CubeCollider` en vivo durante el arrastre (reconstruyendo su forma) y registra un único comando al soltar, restaurando el valor si no es válido; debajo muestra el panel de su transformación local. |
| `void alFijarObjetivo() override` | Si el componente objetivo fijado es un `CubeCollider`, lo toma como collider editado por el panel. |
| `Component * getComponent() override` | Devuelve el `CubeCollider` que edita el panel. |

### [`GUI/ObjetosGUI/Colliders/SettingsColliderEsfera.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Colliders/SettingsColliderEsfera.h)

#### `class SettingsColliderEsfera`

Panel del Inspector para `EsfereCollider`: controles visuales del collider, radio con historial de deshacer y el panel de su transformación local.

| Función | Descripción |
|---|---|
| `void aplicarRadio(float nuevo,float anterior)` | Registra como comando deshacible el cambio de radio del `EsfereCollider` de `anterior` a `nuevo`, reconstruyendo el cuerpo rígido del objeto con el editor o, sin editor, invalidando la forma de colisión.  |
| `explicit SettingsColliderEsfera(GameObject * objeto)` | Construye el panel tomando el primer `EsfereCollider` del objeto y crea un `SettingsTransform` para la transformación local del collider. |
| `~SettingsColliderEsfera()` | Libera el `SettingsTransform` interno del panel. |
| `void setEditor(EditorController * editor)` | Asigna el `EditorController` usado para reconstruir el cuerpo rígido del objeto. |
| `void showDataComponent() override` | Dibuja los controles visuales del collider y el campo de radio, que actualiza el `EsfereCollider` en vivo durante el arrastre (reconstruyendo su forma) y registra un único comando al soltar, restaurando el valor si no es válido; debajo muestra el panel de su transformación local. |
| `void alFijarObjetivo() override` | Si el componente objetivo fijado es un `EsfereCollider`, lo toma como collider editado por el panel. |
| `Component * getComponent() override` | Devuelve el `EsfereCollider` que edita el panel. |

### [`GUI/ObjetosGUI/Colliders/SettingsColliderMalla.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Colliders/SettingsColliderMalla.h)

#### `class SettingsColliderMalla`

Panel del Inspector para `MallaCollider`: controles visuales del collider, modo cóncavo (solo estático), radio con historial de deshacer y el panel de su transformación local.

| Función | Descripción |
|---|---|
| `void aplicarRadio(float nuevo,float anterior)` | Registra como comando deshacible el cambio de radio del `MallaCollider` de `anterior` a `nuevo`, reconstruyendo el cuerpo rígido del objeto con el editor o, sin editor, invalidando la forma de colisión.  |
| `void aplicarConcava(bool nuevo,bool anterior)` | Registra como comando deshacible el cambio del modo cóncavo del `MallaCollider`, recreando el cuerpo rígido si el dueño tiene `RigidBody` o invalidando la forma de colisión si no. |
| `explicit SettingsColliderMalla(GameObject * objeto)` | Construye el panel tomando el primer `MallaCollider` del objeto y crea un `SettingsTransform` para la transformación local del collider. |
| `~SettingsColliderMalla()` | Libera el `SettingsTransform` interno del panel. |
| `void setEditor(EditorController * editor)` | Asigna el `EditorController` usado para reconstruir el cuerpo rígido del objeto. |
| `void showDataComponent() override` | Dibuja los controles visuales del collider, la casilla de malla cóncava y el campo de radio, que actualiza el `MallaCollider` en vivo durante el arrastre (reconstruyendo su forma) y registra un único comando al soltar, restaurando el valor si no es válido; debajo muestra el panel de su transformación local. |
| `void alFijarObjetivo() override` | Si el componente objetivo fijado es un `MallaCollider`, lo toma como collider editado por el panel. |
| `Component * getComponent() override` | Devuelve el `MallaCollider` que edita el panel. |

### [`GUI/ObjetosGUI/Colliders/SettingsColliderTerreno.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Colliders/SettingsColliderTerreno.h)

#### `class SettingsColliderTerreno`

Panel del Inspector para `TerrenoCollider`: controles visuales del collider, información de los bloques de la forma física del terreno, botón para recargar la colisión y el panel de su transformación local.

| Función | Descripción |
|---|---|
| `explicit SettingsColliderTerreno(GameObject * objeto)` | Construye el panel tomando el primer `TerrenoCollider` del objeto y crea un `SettingsTransform` para la transformación local del collider. |
| `void setEditor(EditorController * editor)` | Asigna el `EditorController` usado para reconstruir el cuerpo rígido del objeto. |
| `void showDataComponent() override` | Dibuja los controles visuales del collider, un texto de ayuda con la cantidad de bloques heightfield, de malla y vacíos de la forma, el botón que reconstruye la colisión (con `refreshRigidBody` o invalidando la forma) y la transformación local. |
| `void alFijarObjetivo() override` | Si el componente objetivo fijado es un `TerrenoCollider`, lo toma como collider editado por el panel. |
| `Component * getComponent() override` | Devuelve el `TerrenoCollider` que edita el panel. |
| `~SettingsColliderTerreno()` | Libera el `SettingsTransform` interno del panel. |

### [`GUI/ObjetosGUI/Colliders/SettingsColliderTilemap.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Colliders/SettingsColliderTilemap.h)

#### `class SettingsColliderTilemap`

Panel del Inspector para `TilemapCollider`: controles visuales del collider, texto explicativo, botón para reconstruir la colisión desde los tiles actuales y el panel de su transformación local.

| Función | Descripción |
|---|---|
| `explicit SettingsColliderTilemap(GameObject * objeto)` | Construye el panel tomando el primer `TilemapCollider` del objeto y crea un `SettingsTransform` para la transformación local del collider. |
| `~SettingsColliderTilemap()` | Libera el `SettingsTransform` interno del panel. |
| `void setEditor(EditorController * editor)` | Asigna el `EditorController` usado para reconstruir el cuerpo rígido del objeto. |
| `void showDataComponent() override` | Dibuja los controles visuales del collider, un texto explicativo, el botón que reconstruye la colisión desde los tiles (con `refreshRigidBody` o invalidando la forma) con su ayuda emergente, y la transformación local. |
| `void alFijarObjetivo() override` | Si el componente objetivo fijado es un `TilemapCollider`, lo toma como collider editado por el panel. |
| `Component * getComponent() override` | Devuelve el `TilemapCollider` que edita el panel. |

### [`GUI/ObjetosGUI/Colliders/SettingsColliderVisual.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Colliders/SettingsColliderVisual.h)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline void dibujar(Collider * collider)` | Dibuja los controles visuales comunes de un collider: casilla de visibilidad en la escena, casilla de color personalizado y, si está activa, el selector RGBA del color. |

### [`GUI/ObjetosGUI/Color/SettingsColor.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Color/SettingsColor.h)

#### `class SettingsColor`

Panel del Inspector para el componente `Color`: edita el color auxiliar del objeto y lo aplica.

| Función | Descripción |
|---|---|
| `explicit SettingsColor(GameObject * gameObject)` | Construye el panel para el objeto indicado y registra `Color` como tipo de componente editado. |
| `void showDataComponent() override` | Dibuja el selector del color auxiliar del objeto y lo aplica con `setColor` en cada frame. |
| `Component * getComponent() override` | Devuelve el componente `Color` que edita el panel: el fijado por el Inspector o, si no hay, el primero de ese tipo del objeto. |

### [`GUI/ObjetosGUI/Efectos/SettingsEfectoPantalla.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Efectos/SettingsEfectoPantalla.h)

#### `class SettingsEfectoPantalla`

Panel del Inspector para `EfectoPantalla`: shader del efecto, modo cámara o zona (forma, tamaño y distancia de mezcla), cámara, intensidad, orden, prioridad, fundidos, previsualización en el editor y los parámetros que salen de los uniforms del fragment. Cada ajuste se registra como un paso de deshacer.

| Función | Descripción |
|---|---|
| `SettingsEfectoPantalla(GameObject * objeto,EditorController * editor)` | Construye el panel para el objeto indicado, registra `EfectoPantalla` como tipo editado y guarda el editor usado para deshacer y listar cámaras. |
| `void showDataComponent() override` | Dibuja todos los campos del efecto sobre sus datos; al detectar un cambio guarda el estado previo y, cuando no queda ningún control activo, lo registra como un único comando de deshacer. |
| `Component * getComponent() override` | Devuelve el componente `EfectoPantalla` que edita el panel: el fijado por el Inspector o, si no hay, el primero de ese tipo del objeto. |
| `void releerUniforms(const std::string & ruta)` | Vuelve a leer el fragment y reflejar sus uniforms solo si cambió la ruta o la fecha de modificación del archivo; si no se puede leer, deja la lista vacía y marca la lectura como fallida. |
| `bool editarCamara(funshi::escena::EfectoPantalla & d)` | Dibuja el combo con la cámara activa y los objetos de la escena que tienen `CameraComponent`, avisando si la cámara guardada no existe. Devuelve `true` si cambió la selección. |
| `bool editarParametros(funshi::escena::EfectoPantalla & d)` | Sincroniza los parámetros con los uniforms del shader (o muestra un error si no se lee) y dibuja una sección con un campo por parámetro según su tipo: flotante, vector, color o imagen. Devuelve `true` si algo cambió. |
| `void registrarCambio(EfectoPantalla & efecto)` | Registra como comando deshacible el paso de los datos guardados antes del cambio a los datos actuales del efecto, relocalizando el componente al aplicar. |

### [`GUI/ObjetosGUI/Efectos/SettingsEfectoPantalla.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Efectos/SettingsEfectoPantalla.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool esImagen(const std::string & ruta)` | Indica si la extensión de `ruta` es `.png`, `.jpg`, `.jpeg`, `.bmp` o `.tga`. |

### [`GUI/ObjetosGUI/Escena/SettingsPropiedadesEscena.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Escena/SettingsPropiedadesEscena.h)

#### `class SettingsPropiedadesEscena`

Panel del Inspector para `PropiedadesEscena` de la raíz: en 3D, luz ambiente y niebla; en 2D, color de fondo propio; en ambos, la gravedad. Cada arrastre completo se registra como un solo cambio deshacible.

| Función | Descripción |
|---|---|
| `SettingsPropiedadesEscena(GameObject * raiz,EditorController * editor,DimensionProyecto dimension)` | Construye el panel para la raíz de la escena con el editor y la dimensión del proyecto, y registra `PropiedadesEscena` como tipo editado. |
| `void showDataComponent() override` | Dibuja los campos de las propiedades según la dimensión y, cuando no quedan controles activos, ejecuta un `AjustarPropiedadesEscenaComando` con el estado anterior y el actual. |
| `Component * getComponent() override` | Devuelve el componente `PropiedadesEscena` que edita el panel: el fijado por el Inspector o, si no hay, el primero de ese tipo del objeto. |

### [`GUI/ObjetosGUI/Grid/SettingsGrid.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Grid/SettingsGrid.h)

#### `class SettingsGrid`

Panel del Inspector para `Grid`: visibilidad y color de la grilla infinita, con una nota sobre su densidad fija.

| Función | Descripción |
|---|---|
| `explicit SettingsGrid(GameObject * gameObject)` | Construye el panel para el objeto indicado y registra `Grid` como tipo de componente editado. |
| `void showDataComponent() override` | Dibuja la casilla de visibilidad y el selector de color de la grilla y una nota informativa. |
| `Component * getComponent() override` | Devuelve el componente `Grid` que edita el panel: el fijado por el Inspector o, si no hay, el primero de ese tipo del objeto. |

### [`GUI/ObjetosGUI/Interface/SettingsInterface.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Interface/SettingsInterface.h)

#### `class SettingsInterface`

Panel del Inspector para `InterfaceComponent`: archivo HTML de la interfaz, ancla, desplazamiento, tamaño automático o fijo y orden Z, con la casilla de activo en la cabecera y un origen de arrastre para asignar la interfaz a un campo de script.

| Función | Descripción |
|---|---|
| `explicit SettingsInterface(GameObject * gameObject)` | Construye el panel para el objeto indicado y registra `InterfaceComponent` como tipo de componente editado. |
| `void showDataComponent() override` | Dibuja el campo del archivo `.html`, el ancla, el desplazamiento, el tamaño automático o manual, el valor Z y un botón que actúa como origen de arrastre `COMPONENTE_INTERFAZ` con el nombre del objeto. |
| `bool tieneActivoEnCabecera() override` | Devuelve `true` si el objeto tiene un `InterfaceComponent`. |
| `bool activoEnCabecera() override` | Devuelve `true` si el `InterfaceComponent` existe y está activo. |
| `void fijarActivoEnCabecera(bool activo) override` | Activa o desactiva el `InterfaceComponent` editado. |
| `Component * getComponent() override` | Devuelve el componente `InterfaceComponent` que edita el panel: el fijado por el Inspector o, si no hay, el primero de ese tipo del objeto. |

### [`GUI/ObjetosGUI/Interface/SettingsInterface.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Interface/SettingsInterface.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool esHtml(const std::string & ruta)` | Devuelve `true` si la ruta termina en `.html`, sin distinguir mayúsculas. |

### [`GUI/ObjetosGUI/Interfaz/SettingsCanvasUI.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Interfaz/SettingsCanvasUI.h)

#### `class SettingsComponenteUI`

Plantilla base de los paneles de los componentes de UI del Canvas: registra el tipo `C`, devuelve su componente y delega el dibujo en el método virtual `dibujar(C&)` que implementa cada derivado.

| Función | Descripción |
|---|---|
| `virtual void dibujar(C & componente) = 0` | Método virtual puro que dibuja los campos del componente de UI recibido. |
| `explicit SettingsComponenteUI(GameObject * objeto)` | Construye el panel para el objeto indicado y registra el tipo `C` como componente editado. |
| `Component * getComponent() override` | Devuelve el componente de tipo `C` que edita el panel. |
| `void showDataComponent() override` | Si existe el componente de tipo `C`, lo dibuja con `dibujar`. |

#### `class SettingsCanvas`

Panel del Inspector para `Canvas`: modo de dibujo (pantalla, cámara o mundo), cámara y distancia del plano, píxeles por unidad, orden, modo de escalado con factor fijo o resolución de referencia y mezcla, y un origen de arrastre para asignarlo a scripts.

| Función | Descripción |
|---|---|
| `SettingsCanvas(GameObject * objeto,EditorController * editor)` | Construye el panel del `Canvas` y guarda el editor, usado para ofrecer las cámaras de la escena (puede ser `nullptr`). |
| `void dibujar(Canvas & canvas) override` | Dibuja el origen de arrastre `COMPONENTE_INTERFAZ`, el modo de dibujo con sus campos específicos (cámara y distancia, o píxeles por unidad), el orden y el escalado, acotando cada valor a su rango. |
| `void editarCamara(funshi::escena::Canvas & datos)` | Dibuja el combo con la cámara activa y las cámaras de la escena por nombre, notificando la edición al cambiar y avisando si la cámara guardada no existe. |

#### `class SettingsRectTransformUI`

Panel del Inspector para `RectTransformUI`: preajustes de anclas y pivote, posición, tamaño, anclas mínima y máxima y pivote.

| Función | Descripción |
|---|---|
| `void dibujar(RectTransformUI & rect) override` | Avisa si el objeto no está en un `Canvas`, dibuja el combo de preajustes (nueve posiciones o estirar) que reescribe anclas y pivote, y los campos de posición, tamaño, anclas y pivote acotados a `[0, 1]`. |

#### `class SettingsImagenUI`

Panel del Inspector para `ImagenUI`: textura, color y bloqueo del ratón.

| Función | Descripción |
|---|---|
| `void dibujar(ImagenUI & imagen) override` | Muestra los avisos del elemento y dibuja el campo de imagen, el color RGBA y la casilla de bloqueo del ratón. |

#### `class SettingsPanelUI`

Panel del Inspector para `PanelUI`: color y bloqueo del ratón.

| Función | Descripción |
|---|---|
| `void dibujar(PanelUI & panel) override` | Muestra los avisos del elemento y dibuja el color RGBA y la casilla de bloqueo del ratón. |

#### `class SettingsTextoUI`

Panel del Inspector para `TextoUI`: texto, tamaño de fuente, color, alineación y ajuste de líneas.

| Función | Descripción |
|---|---|
| `void dibujar(TextoUI & texto) override` | Muestra los avisos del elemento y dibuja el texto multilínea, el tamaño de fuente (acotado a 4..512), el color, la alineación y la casilla de ajuste de líneas. |

#### `class SettingsBotonUI`

Panel del Inspector para `BotonUI`: interactividad y colores normal, al pasar por encima y pulsado.

| Función | Descripción |
|---|---|
| `void dibujar(BotonUI & boton) override` | Muestra los avisos del elemento y dibuja la casilla de interactivo, los tres colores de estado y una nota de ayuda. |

#### `class SettingsGrupoUI`

Panel del Inspector para `GrupoUI`: alfa del grupo, interactividad y bloqueo del ratón.

| Función | Descripción |
|---|---|
| `void dibujar(GrupoUI & grupo) override` | Dibuja el deslizador de alfa del grupo (acotado a 0..1) y las casillas de interactivo y bloqueo del ratón. |

#### `class SettingsDeslizadorUI`

Panel del Inspector para `DeslizadorUI`: interactividad, mínimo, máximo, valor, paso y colores de fondo, relleno y perilla.

| Función | Descripción |
|---|---|
| `void dibujar(DeslizadorUI & deslizador) override` | Muestra los avisos del elemento y dibuja interactivo, mínimo y máximo (con el máximo nunca menor al mínimo), valor acotado al rango, paso no negativo y los tres colores. |

#### `class SettingsCasillaUI`

Panel del Inspector para `CasillaUI`: estado marcado, interactividad, texto, tamaño de fuente y colores de fondo, marca y texto.

| Función | Descripción |
|---|---|
| `void dibujar(CasillaUI & casilla) override` | Muestra los avisos del elemento y dibuja las casillas de marcada e interactivo, el texto, el tamaño de fuente acotado y los colores de fondo, marca y texto. |

#### `class SettingsDesplegableUI`

Panel del Inspector para `DesplegableUI`: interactividad, opciones, índice seleccionado, tamaño de fuente y colores de fondo, lista, resalte y texto.

| Función | Descripción |
|---|---|
| `void dibujar(DesplegableUI & desplegable) override` | Muestra los avisos del elemento y dibuja interactivo, las opciones como texto multilínea (una por línea, sin líneas vacías), el índice seleccionado acotado a las opciones, el tamaño de fuente y los cuatro colores. |

### [`GUI/ObjetosGUI/Interfaz/SettingsCanvasUI.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Interfaz/SettingsCanvasUI.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `void avisosElemento(GameObject * objeto)` | Muestra avisos si el objeto no está dentro de un `Canvas` o no tiene `RectTransformUI`. |
| `bool campoComboByte(const char * etiqueta,std::uint8_t & valor,const Texto * opciones,int cantidad)` | Dibuja un combo con hasta 8 opciones traducidas sobre un valor de un byte. Devuelve `true` si cambió la selección. |
| `void campoFraccion2(const char * etiqueta,float * v)` | Dibuja un campo de dos componentes y acota ambos valores al rango `[0, 1]` al editarlos. |

### [`GUI/ObjetosGUI/Interfaz/SettingsInterfazGrafica.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Interfaz/SettingsInterfazGrafica.h)

#### `class SettingsInterfazGrafica`

Panel del Inspector para `InterfazGrafica`: orden Z, lista de capas Nativa, Web y Kotlin para agregar, ordenar, activar y configurar, edición de la capa seleccionada y del estado compartido clave-valor, con la casilla de activa en la cabecera.

| Función | Descripción |
|---|---|
| `explicit SettingsInterfazGrafica(GameObject * gameObject)` | Construye el panel para el objeto indicado y registra `InterfazGrafica` como tipo de componente editado. |
| `void showDataComponent() override` | Dibuja el orden Z, la sección de capas con sus acciones y botones para agregar capas, la sección de la capa seleccionada (widgets del lienzo nativo, archivo HTML y tamaño de la web, o script, clase y recarga de Kotlin) y la sección del estado compartido. |
| `bool tieneActivoEnCabecera() override` | Devuelve `true` si el objeto tiene una `InterfazGrafica`. |
| `bool activoEnCabecera() override` | Devuelve `true` si la `InterfazGrafica` existe y está activa. |
| `void fijarActivoEnCabecera(bool activo) override` | Activa o desactiva la `InterfazGrafica` editada. |
| `Component * getComponent() override` | Devuelve el componente `InterfazGrafica` que edita el panel: el fijado por el Inspector o, si no hay, el primero de ese tipo del objeto. |

### [`GUI/ObjetosGUI/Interfaz/SettingsInterfazGrafica.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Interfaz/SettingsInterfazGrafica.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool terminaEn(const std::string & ruta,const char * extension)` | Devuelve `true` si la extensión de la ruta, en minúsculas, es igual a `extension`. |
| `bool editarTexto(const char * etiqueta,std::string & valor,char * buffer,std::size_t tamano)` | Dibuja un campo de texto sobre una cadena usando el búfer dado. Devuelve `true` y actualiza `valor` si se editó. |
| `int filaCapa(CapaInterfaz & capa,bool seleccionada,bool primera,bool ultima)` | Dibuja la fila de una capa con casilla de activa, nombre seleccionable con tipo, id y z, y botones de subir, bajar y quitar. Devuelve 0 si se eligió, 1 subir, 2 bajar, 3 quitar o -1 si no hubo acción. |

### [`GUI/ObjetosGUI/Light/SettingsLight.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Light/SettingsLight.h)

#### `class SettingsLight`

Panel del Inspector para `Light`: tipo de luz, colores difuso, ambiente y especular, ángulo de corte para luces spot y atenuación para luces no direccionales.

| Función | Descripción |
|---|---|
| `explicit SettingsLight(GameObject * gameObject)` | Construye el panel para el objeto indicado y registra `Light` como tipo de componente editado. |
| `void showDataComponent() override` | Dibuja el tipo de luz, los tres colores, el ángulo de corte si es spot y, si no es direccional, una sección con las atenuaciones constante, lineal y cuadrática. |
| `Component * getComponent() override` | Devuelve el componente `Light` que edita el panel: el fijado por el Inspector o, si no hay, el primero de ese tipo del objeto. |

### [`GUI/ObjetosGUI/Material/EditorMaterialGUI.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Material/EditorMaterialGUI.h)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool dibujarEditorMaterial(Material & material,int & presetAplicado,IPreviewMaterial * preview=nullptr,const std::string & clave=std::string (),const EntornoPanel * entorno=nullptr)` | Dibuja el editor de un material: preajuste, colores difuso, ambiente, especular y emisión, brillo, doble cara, opacidad, modo de transparencia con umbral de recorte, los cuatro mapas de textura y shaders personalizados; con `preview` disponible invalida y vuelve a renderizar la esfera de muestra de `clave` y la muestra. Devuelve `true` si el material cambió. |

### [`GUI/ObjetosGUI/Material/SettingsMaterial.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Material/SettingsMaterial.h)

#### `class SettingsMaterial`

Panel del Inspector para `Material`: delega en `dibujarEditorMaterial` con una vista previa opcional identificada por el id del objeto.

| Función | Descripción |
|---|---|
| `SettingsMaterial(GameObject * gameObject,IPreviewMaterial * preview=nullptr)` | Construye el panel para el objeto indicado con la vista previa opcional y registra `Material` como tipo editado. |
| `~SettingsMaterial()` | Destructor; no libera recursos propios. |
| `void showDataComponent() override` | Dibuja el editor del material del objeto con la clave de vista previa `material:<id>`. |
| `Component * getComponent() override` | Devuelve el componente `Material` que edita el panel: el fijado por el Inspector o, si no hay, el primero de ese tipo del objeto. |

### [`GUI/ObjetosGUI/Materiales/SettingsMateriales.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Materiales/SettingsMateriales.h)

#### `class SettingsMateriales`

Panel del Inspector para `Materiales`, los materiales por región de la malla: sincroniza las regiones con las submallas del `Model`, permite agregar y quitar regiones y edita el material de cada una con `dibujarEditorMaterial`.

| Función | Descripción |
|---|---|
| `SettingsMateriales(GameObject * gameObject,EditorController * editor,IPreviewMaterial * preview=nullptr)` | Construye el panel con el objeto, el editor (para obtener la malla del `AssetManager`) y la vista previa opcional, y registra `Materiales` como tipo editado. |
| `~SettingsMateriales()` | Destructor; no libera recursos propios. |
| `void showDataComponent() override` | Dibuja una nota, el botón que sincroniza las regiones con los nombres de material de las submallas del modelo, el campo para agregar una región nueva con su mensaje de resultado y una sección por región con su editor de material y el botón para quitarla. |
| `Component * getComponent() override` | Devuelve el componente `Materiales` que edita el panel: el fijado por el Inspector o, si no hay, el primero de ese tipo del objeto. |

### [`GUI/ObjetosGUI/Model/SettingsModel.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Model/SettingsModel.h)

#### `class SettingsModel`

Panel del Inspector para `Model`: malla asignable por arrastre o selector del proyecto, capa de dibujado, prioridad de render, modo de impostor y las cotas de la caja envolvente, con cambios deshacibles.

| Función | Descripción |
|---|---|
| `void asignarRuta(const std::string & ruta)` | Asigna la ruta de malla al `Model` como comando deshacible; la ignora si es igual a la actual o si Assimp no puede leer su formato, informándolo en `stderr`. |
| `explicit SettingsModel(GameObject * objeto)` | Construye el panel tomando el primer `Model` del objeto y lo registra como tipo editado. |
| `void showDataComponent() override` | Dibuja el campo de la malla (con soltado y selector filtrado por formatos de Assimp), la capa de dibujado, la prioridad de render y el modo de impostor como comandos deshacibles, y las dimensiones y el centro de la caja envolvente si está disponible. |
| `void alFijarObjetivo() override` | Si el componente objetivo fijado es un `Model`, lo toma como modelo editado por el panel. |
| `Component * getComponent() override` | Devuelve el `Model` que edita el panel. |

### [`GUI/ObjetosGUI/Particulas/SettingsAnimadorEsqueletico.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Particulas/SettingsAnimadorEsqueletico.h)

#### `class SettingsAnimadorEsqueletico`

Panel del Inspector para `AnimadorEsqueletico`: reproducción, bucle, velocidad, duración del blending, root motion, huesos ocultos, clip activo, diagrama de estados y acceso a la pestaña Animaciones.

| Función | Descripción |
|---|---|
| `explicit SettingsAnimadorEsqueletico(GameObject * gameObject)` | Construye el panel para el objeto indicado y registra `AnimadorEsqueletico` como tipo de componente editado. |
| `void showDataComponent() override` | Dibuja los controles de reproducción y los huesos ocultos; si el `Model` del objeto tiene esqueleto con clips, ofrece un combo de clips (con datos de huesos, clips y tiempo) y si no, un texto libre. Incluye reiniciar, el diagrama de estados con su estado o error y el botón que publica `AbrirEnAnimaciones`; marca el objeto como modificado al cambiar algo. |
| `Component * getComponent() override` | Devuelve el componente `AnimadorEsqueletico` que edita el panel: el fijado por el Inspector o, si no hay, el primero de ese tipo del objeto. |

### [`GUI/ObjetosGUI/Particulas/SettingsAnimadorEsqueletico.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Particulas/SettingsAnimadorEsqueletico.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool esGrafoJson(const std::string & ruta)` | Indica si `ruta` no está vacía y tiene extensión `.json` (sin distinguir mayúsculas), que es el formato del grafo de estados de animación. |

### [`GUI/ObjetosGUI/Particulas/SettingsAnimadorTransform.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Particulas/SettingsAnimadorTransform.h)

#### `class SettingsAnimadorTransform`

Panel del Inspector para `AnimadorTransform`: reproducción, bucle, velocidad, clip `.anim.json` con su tiempo y reinicio, diagrama de estados y acceso a la pestaña Animaciones.

| Función | Descripción |
|---|---|
| `explicit SettingsAnimadorTransform(GameObject * gameObject)` | Construye el panel para el objeto indicado y registra `AnimadorTransform` como tipo de componente editado. |
| `void showDataComponent() override` | Dibuja los controles de reproducción, el campo del clip (por soltado o selector, guardado relativo), la información del clip con el tiempo editable y reiniciar (aplicando la pose al objeto) o su error, el diagrama de estados y el botón que publica `AbrirEnAnimaciones`. |
| `Component * getComponent() override` | Devuelve el componente `AnimadorTransform` que edita el panel: el fijado por el Inspector o, si no hay, el primero de ese tipo del objeto. |

### [`GUI/ObjetosGUI/Particulas/SettingsAnimadorTransform.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Particulas/SettingsAnimadorTransform.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool esClipJson(const char * ruta)` | Devuelve `true` si la ruta no es nula ni vacía y su extensión es `.json`, sin distinguir mayúsculas. |

### [`GUI/ObjetosGUI/Particulas/SettingsEmisorParticulas.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Particulas/SettingsEmisorParticulas.h)

#### `class SettingsEmisorParticulas`

Panel del Inspector para `EmisorParticulas`: activo, partículas por segundo, rangos de vida, velocidad y tamaño, color, dirección, dispersión, gravedad, rozamiento, rotación, perfil de efecto JSON y textura de partícula.

| Función | Descripción |
|---|---|
| `explicit SettingsEmisorParticulas(GameObject * gameObject)` | Construye el panel para el objeto indicado y registra `EmisorParticulas` como tipo de componente editado. |
| `void showDataComponent() override` | Dibuja los parámetros del emisor sobre `ParametrosEmisor`, el campo del perfil de efecto con su error o nombre cargado, y el campo de la textura de partícula. |
| `Component * getComponent() override` | Devuelve el componente `EmisorParticulas` que edita el panel: el fijado por el Inspector o, si no hay, el primero de ese tipo del objeto. |

### [`GUI/ObjetosGUI/Particulas/SettingsEmisorParticulas.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Particulas/SettingsEmisorParticulas.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool esPerfilJson(const std::string & ruta)` | Devuelve `true` si la extensión de la ruta es `.json`, sin distinguir mayúsculas. |

### [`GUI/ObjetosGUI/Particulas/SettingsSocketHueso.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Particulas/SettingsSocketHueso.h)

#### `class SettingsSocketHueso`

Panel del Inspector para `SocketHueso`: activación y nombre del hueso al que se ancla.

| Función | Descripción |
|---|---|
| `explicit SettingsSocketHueso(GameObject * gameObject)` | Construye el panel para el objeto indicado y registra `SocketHueso` como tipo de componente editado. |
| `void showDataComponent() override` | Dibuja la casilla de activo y el campo de texto del nombre del hueso. |
| `Component * getComponent() override` | Devuelve el componente `SocketHueso` que edita el panel: el fijado por el Inspector o, si no hay, el primero de ese tipo del objeto. |

### [`GUI/ObjetosGUI/RigidBody/SettingsRigidBody.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/RigidBody/SettingsRigidBody.h)

#### `class SettingsRigidBody`

Panel del Inspector para `RigidBody`: masa, gravedad y su escala, fricción, sensor, capa de colisión, modo CCD, posibilidad de dormir y bloqueo de ejes de posición y rotación, con la casilla de activo en la cabecera.

| Función | Descripción |
|---|---|
| `explicit SettingsRigidBody(GameObject * objeto)` | Construye el panel tomando el primer `RigidBody` del objeto y lo registra como tipo editado. |
| `void setEditor(EditorController * editor)` | Asigna el `EditorController` usado para reconstruir el cuerpo cuando pasa de estático a dinámico o viceversa. |
| `void showDataComponent() override` | Dibuja los campos del cuerpo rígido; si la masa cruza entre 0 (estático) y un valor positivo, reconstruye el cuerpo con `refreshRigidBody`. |
| `bool tieneActivoEnCabecera() override` | Devuelve `true` si el panel tiene un `RigidBody`. |
| `bool activoEnCabecera() override` | Devuelve `true` si el `RigidBody` existe y está activo. |
| `void fijarActivoEnCabecera(bool activo) override` | Activa o desactiva el `RigidBody` editado. |
| `void alFijarObjetivo() override` | Si el componente objetivo fijado es un `RigidBody`, lo toma como cuerpo editado por el panel. |
| `Component * getComponent() override` | Devuelve el `RigidBody` que edita el panel. |

### [`GUI/ObjetosGUI/Script/SettingsScript.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Script/SettingsScript.h)

#### `class SettingsScript`

Panel del Inspector para `Script`: renombrado del componente, fuente del script (`.cpp`, `.java`, `.rs` o `.kt`) con recompilación, y edición de los campos serializados reflejados (escalares, referencias, listas y grupos).

| Función | Descripción |
|---|---|
| `explicit SettingsScript(Script * script)` | Construye el panel para el `Script` indicado y lo registra como tipo editado. |
| `void iniciarEdicionNombre()` | Copia el nombre actual del componente al búfer de edición y activa el modo de renombrado. |
| `bool estaEditandoNombre() const` | Devuelve `true` si el panel está en modo de renombrado. |
| `void showDataComponent() override` | Dibuja el renombrado si está activo, el campo de la fuente del script (al soltarla o elegirla fija la ruta y difiere la carga al frame siguiente), la recompilación por doble clic o botón, y un editor por cada campo reflejado según su tipo, escribiendo los cambios en la instancia viva. |
| `void alFijarObjetivo() override` | Si el componente objetivo fijado es un `Script`, lo toma como script editado por el panel. |
| `Component * getComponent() override` | Devuelve el `Script` que edita el panel. |

### [`GUI/ObjetosGUI/Script/SettingsScriptCampos.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Script/SettingsScriptCampos.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool campoReferencia(std::string & nombre,const char * vacio,const char * ayuda)` | Dibuja un campo de referencia sin etiqueta con el nombre guardado o el texto de vacío y un menú para quitarla. Devuelve `true` si se quitó una referencia existente. |

### [`GUI/ObjetosGUI/Script/SettingsScriptDetalle.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Script/SettingsScriptDetalle.h)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool editarReferenciaObjeto(std::string & nombre)` | Dibuja un campo de referencia a objeto que acepta objetos arrastrados desde la jerarquía (`ENTITY_NODE`) y guarda su nombre. Devuelve `true` si la referencia cambió. |
| `bool editarReferenciaComponente(std::string & nombre,const std::string & tipo)` | Dibuja un campo de referencia a componente que acepta el arrastre `COMPONENTE_INTERFAZ` cuando `tipo` es `InterfaceComponent` o `Canvas`, guardando el nombre del objeto dueño. Devuelve `true` si cambió. |
| `bool editarScalar(ReflejoScripts::ValorCampo & valor,const ReflejoScripts::DefCampo * def=nullptr)` | Dibuja sin etiqueta el widget de un valor reflejado según su tipo: entero, flotante o doble (deslizador si `def` tiene rango), booleano, texto, vector 3 o referencia a objeto. Devuelve `true` si modificó `valor`. |
| `bool etiquetaElemento(int indice)` | Dibuja en la columna de etiquetas el índice de un elemento de lista y un botón para quitarlo, dejando el cursor en la columna del valor. Devuelve `true` si se pulsó quitar. |

### [`GUI/ObjetosGUI/Script/SettingsScriptGUI.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Script/SettingsScriptGUI.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool esFuenteScript(const std::string & ruta)` | Devuelve `true` si la extensión de la ruta es `.cpp`, `.java`, `.rs` o `.kt`. |
| `template<typename T,typename Editar> bool editarLista(const std::string & nombre,std::vector<T> & lista,const T & nuevo,Editar editar)` | Dibuja una lista de un campo serializado como sección con su cantidad, una fila por elemento editada con `editar` y un botón para quitarla, y un botón para agregar `nuevo` al final. Devuelve `true` si la lista cambió. |
| `bool editarGrupo(const std::vector<ReflejoScripts::DefCampo> & subcampos,std::vector<ReflejoScripts::ValorCampo> & valores)` | Dibuja una fila por subcampo del grupo con su nombre y su valor editado con `editarScalar`. Devuelve `true` si algún valor cambió. |

### [`GUI/ObjetosGUI/SelectorArchivoProyecto.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/SelectorArchivoProyecto.h)

#### `class SelectorArchivoProyecto`

Popup que lista los archivos del proyecto que pasan un filtro (hasta `kMaximo`), con icono, ruta relativa y buscador, y devuelve la ruta elegida. Se usa desde los campos de asset de los paneles del Inspector.

| Función | Descripción |
|---|---|
| `void abrir(const EntornoPanel & entorno,const Filtro & filtro)` | Recorre recursivamente la carpeta del proyecto recogiendo hasta `kMaximo` archivos que pasan el filtro, los ordena por ruta relativa, calcula la posición y el ancho del popup debajo del campo actual y lo abre. |
| `bool dibujar(const EntornoPanel & entorno,const std::string & actual,const Textos & textos,std::string & elegida)` | Dibuja el popup si está abierto, con buscador, fila opcional "ninguno" y las entradas filtradas con su icono, resaltando la actual. Devuelve `true` en el frame en que se elige una fila, dejando en `elegida` la ruta absoluta o una cadena vacía. |
| `static std::string extension(const std::string & ruta)` | Devuelve la extensión de la ruta en minúsculas e incluyendo el punto. |

#### `struct SelectorArchivoProyecto::Textos`

Textos del popup del selector: pista del buscador, mensaje cuando no hay archivos y etiqueta opcional de la fila "ninguno" para quitar la ruta.

#### `struct SelectorArchivoProyecto::Entrada`

Archivo listado por el selector: ruta absoluta y ruta relativa a la carpeta del proyecto.

#### `struct CampoArchivo`

Configuración de una fila de archivo del Inspector: etiqueta, texto que se muestra cuando no hay archivo y si la lista ofrece la fila para quitarlo.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool campoArchivo(const EntornoPanel * entorno,const CampoArchivo & campo,const std::string & actual,const SelectorArchivoProyecto::Filtro & filtro,std::string & nueva)` | Dibuja una fila de archivo con icono y nombre, que acepta archivos soltados desde el explorador (`ARCHIVO_PATH`) y abre un selector compartido con el botón de elegir; ignora rutas que no pasan el filtro. Devuelve `true` si la ruta resultante en `nueva` difiere de `actual`. |

### [`GUI/ObjetosGUI/SelectorArchivoProyecto.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/SelectorArchivoProyecto.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::string minusculas(std::string texto)` | Devuelve una copia del texto convertida a minúsculas. |

### [`GUI/ObjetosGUI/SettingsComponent.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/SettingsComponent.h)

#### `struct EntornoPanel`

Datos que el Inspector entrega a cada panel antes de dibujarlo: el `EditorController`, el `GameObject` inspeccionado, el gestor de iconos y el `FileManager` del proyecto.

#### `class SettingsComponent`

Clase base abstracta de los paneles del Inspector que editan un componente. Guarda el nombre del tipo, el componente objetivo, el editor y el entorno del panel; cada derivado implementa `showDataComponent` para dibujar sus campos y `getComponent` para devolver el componente editado.

| Función | Descripción |
|---|---|
| `SettingsComponent() = default` | Constructor por defecto. |
| `explicit SettingsComponent(const std::string & tipo)` | Construye el panel guardando el nombre del tipo de componente que edita. |
| `virtual ~SettingsComponent() = default` | Destructor virtual por defecto. |
| `virtual void showDataComponent() = 0` | Método virtual puro que dibuja con ImGui los campos del componente. |
| `virtual Component * getComponent() = 0` | Método virtual puro que devuelve el componente que edita el panel. |
| `virtual bool retieneFoco() const` | Indica si, mientras el panel está desplegado, el objeto conserva la selección ante clics en la escena. La implementación base devuelve `false`. |
| `virtual void alFijarObjetivo()` | Gancho virtual que se invoca al fijar el componente objetivo; la implementación base no hace nada. |
| `const std::string & getTipoComponente() const` | Devuelve el nombre del tipo de componente que edita el panel. |
| `void fijarObjetivo(Component * componente)` | Fija el componente concreto que edita el panel e invoca `alFijarObjetivo`. |
| `Component * componenteDelPanel()` | Devuelve el componente objetivo fijado o, si no hay, el que devuelve `getComponent`. |
| `void setMostrarVisualesDepuracion(bool mostrar)` | Activa o desactiva la visualización de ayudas de depuración del panel. |
| `void fijarEditor(EditorController * editor)` | Asigna el `EditorController` del panel, también en su entorno. |
| `void fijarContexto(const EntornoPanel & contexto)` | Copia el entorno del panel y toma de él el editor. |
| `void setEditorEventBus(EditorEventBus * bus)` | Asigna el bus de eventos internos del editor (puntero no propietario). |
| `virtual bool tieneActivoEnCabecera()` | Indica si el componente tiene una bandera de activo que el Inspector muestra como casilla en la cabecera de la caja. La implementación base devuelve `false`. |
| `virtual bool activoEnCabecera()` | Devuelve el valor de la bandera de activo de la cabecera. La implementación base devuelve `true`. |
| `virtual void fijarActivoEnCabecera(bool)` | Cambia la bandera de activo de la cabecera. La implementación base no hace nada. |

### [`GUI/ObjetosGUI/SettingsObjectInterface.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/SettingsObjectInterface.h)

#### `class SettingsObjectInterface`

Ventana Inspector del editor, derivada de `GeneralUserInterface`. Muestra el nombre, id y etiqueta del objeto seleccionado y un panel `SettingsComponent` por componente (creados según `CatalogoComponentes`), con menú por componente, arrastre, alta y baja de componentes, soltado de archivos y edición replicada sobre varios objetos seleccionados; se reconcilia con los eventos de la escena.

| Función | Descripción |
|---|---|
| `std::vector<GameObject * > otrosSeleccionados() const` | Devuelve los demás objetos seleccionados en el editor, sin el inspeccionado ni la raíz; vacío si el inspeccionado es la raíz o no forma parte de la selección. |
| `void dibujarCabeceraMultiple(std::size_t cantidad)` | Dibuja la cabecera del Inspector para selección múltiple: icono de objeto, cantidad de objetos seleccionados y un texto de ayuda. |
| `void cerrarEdicionMultiple()` | Cierra la edición replicada: obtiene el comando de réplica sobre los demás objetos (marcándolos modificados y refrescando su cuerpo rígido) y lo agrupa con los comandos que apiló el panel principal durante la edición en un único paso de deshacer. |
| `void agregarEnSeleccion(const DescriptorComponente & descriptor,const std::vector<GameObject * > & objetos)` | Agrega el componente del descriptor a cada objeto que lo admite, mediante un `ComandoAgrupado` de `AgregarComponenteComando` ejecutado en el gestor de comandos. |
| `void quitarEnSeleccion(const std::string & clave,const std::vector<GameObject * > & objetos)` | Quita de cada objeto el componente identificado por la clave, si coincide con el primero de su tipo, mediante un `ComandoAgrupado` de `QuitarComponenteComando`. |
| `void desvincular()` | Libera todos los paneles de componente y deja el Inspector sin objeto ni etiqueta sincronizada. |
| `void reconciliarComponentes()` | Ante un alta o baja de componente, incrementa el contador de reconciliaciones, borra los paneles huérfanos y crea los que faltan, conservando los vigentes. |
| `void purgarSettingsHuerfanos()` | Elimina los paneles cuyo componente no está en la lista viva del objeto o cuyo tipo no coincide con el esperado; si el objeto no tiene componentes, los elimina todos. |
| `void crearSettingsFaltantes()` | Recorre los descriptores de `CatalogoComponentes` en orden y crea un panel para cada componente del objeto que aún no tiene uno (en la raíz, solo los de `soloRaiz`), fijando su objetivo y el bus del editor; actualiza el contador de paneles creados. |
| `bool tieneSettingsPara(Component * componente)` | Devuelve `true` si algún panel existente edita ese componente. |
| `SettingsObjectInterface(GameObject * object,bool stateGUI)` | Construye la ventana `Settings` con la visibilidad indicada, crea la lista de paneles y carga los del objeto si tiene componentes. |
| `~SettingsObjectInterface()` | Cancela la suscripción al bus de eventos de la escena, libera los paneles y la lista que los contiene. |
| `void setEditor(EditorController * editor)` | Asigna el `EditorController` y, si ya hay objeto inspeccionado, crea los paneles que falten. |
| `DimensionProyecto dimensionProyecto() const` | Devuelve la dimensión vigente del proyecto (2D o 3D) consultando al proveedor inyectado, o el valor guardado (3D) si no hay proveedor. |
| `void setDimensionProvider(std::function<DimensionProyecto ()> provider)` | Asigna la función que informa la dimensión del proyecto, usada para filtrar los componentes que se ofrecen. |
| `void setMostrarVisualesDepuracion(bool mostrar)` | Activa o desactiva la visualización de ayudas de depuración. |
| `void setAudioEngine(AudioEngine * motor)` | Asigna el motor de audio que usan los paneles de audio para previsualizar (puede ser `nullptr`). |
| `void setEventBus(EventBus * bus)` | Cambia el bus de eventos de la escena: cancela la suscripción anterior y se suscribe al nuevo para desvincularse al borrar el objeto inspeccionado o limpiar la escena, y reconciliar los paneles ante cambios de estructura de componentes fuera del recorrido de dibujo. |
| `void setEditorEventBus(EditorEventBus * bus)` | Asigna el bus de eventos internos del editor que se pasa a los paneles. |
| `void setResolutorIconos(IResolutorIconos * resolutor)` | Asigna el resolvedor de iconos de componente; con `nullptr` los componentes se listan sin icono. |
| `void setIconosGUI(IconosGUI * iconos)` | Asigna el gestor de iconos de archivos y del objeto. |
| `void setArchivos(const FileManager * archivos)` | Asigna el `FileManager` del proyecto, usado para elegir assets desde los paneles. |
| `void setPreviewMaterial(IPreviewMaterial * preview)` | Asigna la vista previa de material que muestran los paneles de material (puede ser `nullptr`). |
| `void loadComponents()` | Elimina los paneles huérfanos y crea los que faltan para el objeto inspeccionado, sin contar como reconciliación. |
| `size_t reconstruccionesSettings() const` | Devuelve la cantidad de reconciliaciones disparadas por altas o bajas de componentes. |
| `size_t settingsCreados() const` | Devuelve el total acumulado de paneles de componente creados. |
| `SettingsComponent * settingsEnIndice(size_t indice)` | Devuelve el panel en la posición indicada, o `nullptr` si está fuera de rango. |
| `void setTargetObject(GameObject * newObject)` | Cambia el objeto inspeccionado sin recrear la ventana: libera los paneles y carga los del nuevo objeto; con `nullptr` se desvincula. No hace nada si es el mismo objeto. |
| `virtual GameObject * getObjectInInspector()` | Devuelve el objeto inspeccionado, o `nullptr` si no hay ninguno. |
| `void initGUI() override` | Aplica el estilo del Inspector, abre la ventana ImGui con su título y banderas y empuja el puntero del objeto como ID. |
| `void contentGUI() override` | Dibuja el contenido del Inspector: cabecera con nombre, id y etiqueta (o la cabecera múltiple), una caja por componente con icono, casilla de activo, menú (renombrar, copiar, pegar, mover, eliminar) y su panel, arrastre de componentes y archivos, y el menú de agregar componente filtrado por el catálogo. Aplica al final las operaciones diferidas y la edición replicada. |
| `void endGUI() override` | Quita el ID del objeto, cierra la ventana ImGui y restaura el estilo. |
| `void printGUI() override` | Si la ventana está visible, ejecuta `initGUI`, `contentGUI` y `endGUI`. |

### [`GUI/ObjetosGUI/Skybox/SelectorArchivoCubemap.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Skybox/SelectorArchivoCubemap.h)

#### `struct SelectorArchivoCubemap::Dimensiones`

Ancho y alto en píxeles de una cara de cubemap; valores en 0 indican que no se pudo medir.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline bool esImagenCubemap(const std::string & ruta)` | Devuelve `true` si la ruta tiene una extensión de imagen admitida como cara de cubemap: png, jpg, jpeg, tga, bmp, psd o hdr. |
| `inline int carasSinAsignar(const std::string rutas[kCaras])` | Devuelve cuántas de las seis rutas de caras están vacías. |
| `inline int caraConDimensionDistinta(const Dimensiones d[kCaras])` | Devuelve el índice de la primera cara medida cuyo tamaño difiere del de la cara +X, o -1 si todas coinciden o la +X no se pudo medir. |

### [`GUI/ObjetosGUI/Skybox/SettingsSkybox.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Skybox/SettingsSkybox.h)

#### `class SettingsSkybox`

Panel del Inspector para `Skybox`: visibilidad y las seis caras del cubemap, con avisos de caras sin asignar o de tamaño distinto, y un botón para ir a las propiedades de la escena.

| Función | Descripción |
|---|---|
| `void sondearDimensiones(const std::string rutas[SelectorArchivoCubemap::kCaras])` | Mide con `StbImageLoader` solo las caras cuya ruta cambió desde la última medición, dejando en cero las vacías o ilegibles. |
| `explicit SettingsSkybox(GameObject * gameObject,EditorController * editor=nullptr)` | Construye el panel para el objeto indicado con el editor opcional y registra `Skybox` como tipo editado. |
| `void showDataComponent() override` | Dibuja la visibilidad y un campo de imagen por cara (+X a -Z), avisa cuántas caras faltan o cuál mide distinto que la +X, y ofrece un botón que selecciona la raíz de la escena. |
| `Component * getComponent() override` | Devuelve el componente `Skybox` que edita el panel: el fijado por el Inspector o, si no hay, el primero de ese tipo del objeto. |

### [`GUI/ObjetosGUI/Skybox/SettingsSkybox.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Skybox/SettingsSkybox.cpp)

#### `struct SettingsSkybox::showDataComponent::Cara`

Estructura local de `SettingsSkybox::showDataComponent` que asocia a cada cara del cubemap su texto y los punteros a su getter y setter de `Skybox`.

### [`GUI/ObjetosGUI/Sombras/SettingsSombras.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Sombras/SettingsSombras.h)

#### `class SettingsSombras`

Panel del Inspector para `Sombras`: proyección de sombra, resolución del mapa, sesgo, fuerza y radio (luz direccional) o distancia (luces spot y puntual).

| Función | Descripción |
|---|---|
| `explicit SettingsSombras(GameObject * gameObject)` | Construye el panel para el objeto indicado y registra `Sombras` como tipo de componente editado. |
| `void showDataComponent() override` | Dibuja la casilla de proyectar sombra, la resolución (256 a 4096), el sesgo y la fuerza; según el tipo de la `Light` del objeto, el radio del área si es direccional o la distancia en otro caso. |
| `Component * getComponent() override` | Devuelve el componente `Sombras` que edita el panel: el fijado por el Inspector o, si no hay, el primero de ese tipo del objeto. |

### [`GUI/ObjetosGUI/Sprite/SettingsSpriteRenderer.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Sprite/SettingsSpriteRenderer.h)

#### `class SettingsSpriteRenderer`

Panel del Inspector para `SpriteRenderer`: textura asignable por arrastre o selector, acceso a la pestaña Sprites, filtro de píxel, tamaño en unidades de mundo, tinte RGBA y región UV.

| Función | Descripción |
|---|---|
| `void asignarTextura(const std::string & ruta)` | Asigna la textura al sprite como comando deshacible; la ignora si es igual a la actual o si no se pueden leer las dimensiones de la imagen. Una ruta vacía quita la textura. |
| `explicit SettingsSpriteRenderer(GameObject * objeto)` | Construye el panel para el objeto indicado y registra `SpriteRenderer` como tipo de componente editado. |
| `void showDataComponent() override` | Dibuja el campo de textura (con soltado y selector de imágenes), el botón que publica `AbrirEnEditorSprites`, la casilla de filtro cercano (marcando el objeto como modificado), el tamaño, el tinte y la región UV con su ayuda. |
| `Component * getComponent() override` | Devuelve el componente `SpriteRenderer` que edita el panel: el fijado por el Inspector o, si no hay, el primero de ese tipo del objeto. |

### [`GUI/ObjetosGUI/Terreno/SettingsTerreno.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Terreno/SettingsTerreno.h)

#### `class SettingsTerreno`

Panel del Inspector para `Terreno`: archivo de datos `.ftern`, cambio de resolución, generación procedural o plano, medidas, distancia de detalle, contraste de mezcla, capas de pintura y los pinceles de edición en la escena.

| Función | Descripción |
|---|---|
| `SettingsTerreno(GameObject * objeto,EditorController * editor)` | Construye el panel para el objeto indicado con el editor (usado para comandos, pinceles y reconstrucción de colisión) y registra `Terreno` como tipo editado. |
| `Component * getComponent() override` | Devuelve el componente `Terreno` que edita el panel: el fijado por el Inspector o, si no hay, el primero de ese tipo del objeto. |
| `void showDataComponent() override` | Dibuja las secciones de datos y generación y, si el terreno tiene datos, los pinceles, las medidas y las capas; al final muestra el último mensaje como nota o como error. |
| `void dibujarDatos(Terreno & terreno)` | Dibuja el campo del archivo `.ftern` (cargándolo al elegirlo), el selector de vértices y su cantidad, el último error y los botones de guardar o volver a cargar cuando hay cambios sin guardar. |
| `void dibujarVertices(Terreno & terreno)` | Dibuja el combo para cambiar los vértices por lado con avisos de pérdida de detalle o de memoria y, al aplicar, remuestrea el terreno y ejecuta un `ResolucionTerrenoComando` con los datos anteriores y nuevos. |
| `void dibujarGenerar(Terreno & terreno)` | Dibuja la sección de generación (tipo, resolución, tamaño, semilla con sorteo y nivel del plano) y, al pulsar Generar o Crear plano, crea los datos en la ruta de destino informando el resultado o el error. |
| `void dibujarMedidas(Terreno & terreno)` | Dibuja el tamaño del terreno, que se aplica al soltar el control, y los campos de distancia de detalle y contraste de mezcla. |
| `void dibujarCapas(Terreno & terreno)` | Dibuja una sección por capa con nombre, color, textura, tamaño, mapa normal y su fuerza, anti-repetición y quitar, más el botón de agregar capa; agregar o quitar se registra como `CapasTerrenoComando` y ajusta la capa del pincel. |
| `void dibujarPinceles(Terreno & terreno)` | Marca el panel como abierto en `HerramientaTerreno` y dibuja la grilla de pinceles (ninguno, subir, bajar, fijar, suavizar, pintar, hueco, tapar) con radio, fuerza, dureza, altura y la lista de capas para pintar según el modo. |
| `std::string rutaDestino(const Terreno & terreno) const` | Devuelve la ruta de datos actual del terreno o, si no tiene, `<raíz de assets>/Terrenos/<objeto>.ftern` con un sufijo numérico si ya existe. Devuelve una cadena vacía si no hay raíz de assets. |
| `void datosReemplazados()` | Reconstruye el cuerpo rígido del objeto con `refreshRigidBody` para que la colisión use los datos nuevos del terreno. |

### [`GUI/ObjetosGUI/Terreno/SettingsTerreno.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Terreno/SettingsTerreno.cpp)

#### `struct (anónimo)::OpcionPreset`

Opción del combo de tipos de terreno: identificador del preset de generación en `FunshiEngineAssets` y texto traducible que se muestra.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `void textoRol(TemaEditor::RolColor rol,const char * texto)` | Muestra el texto como campo multilínea seleccionable con el color del rol indicado (error o aviso). |
| `bool comboResolucion(const char * etiqueta,int & indice)` | Dibuja un combo con las resoluciones de terreno disponibles (33 a 4097 vértices por lado). Devuelve `true` si cambió el índice elegido. |
| `bool esFtern(const std::string & ruta)` | Devuelve `true` si la extensión de la ruta es exactamente `.ftern`. |
| `bool esImagen(const std::string & ruta)` | Indica si `TiposArchivo::clasificar` reconoce `ruta` como imagen. |
| `std::string nombreArchivo(const char * nombreObjeto)` | Devuelve un nombre de archivo a partir del nombre del objeto (o `Terreno` si está vacío), reemplazando por `_` los caracteres que el sistema de archivos rechaza. |

### [`GUI/ObjetosGUI/Terreno/SettingsTerrenoPinceles.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Terreno/SettingsTerrenoPinceles.cpp)

#### `struct (anónimo)::BotonPincel`

Botón de la grilla de pinceles del terreno: texto, si selecciona un pincel o lo suelta y el modo de pincel asociado.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool filaDeslizador(const char * texto,float * valor,float minimo,float maximo,ImGuiSliderFlags banderas=0)` | Dibuja una fila con un deslizador de flotante al ancho completo del valor. Devuelve `true` si cambió. |

### [`GUI/ObjetosGUI/Tilemap/SettingsTilemap.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Tilemap/SettingsTilemap.h)

#### `class SettingsTilemap`

Panel del Inspector para `Tilemap`: asigna el tileset (desde JSON o generándolo a partir de una imagen), administra las capas, elige herramienta y tile de la paleta y edita la colisión por tile. Retiene el foco del objeto porque el pintado se hace con clics en la escena mediante `HerramientaTilemap`.

| Función | Descripción |
|---|---|
| `SettingsTilemap(GameObject * objeto,EditorController * editor)` | Construye el panel para el objeto indicado con el editor (que provee `HerramientaTilemap`) y registra `Tilemap` como tipo editado. |
| `Component * getComponent() override` | Devuelve el componente `Tilemap` que edita el panel: el fijado por el Inspector o, si no hay, el primero de ese tipo del objeto. |
| `void showDataComponent() override` | Dibuja el tileset y la imagen en espera; sin tileset válido muestra una nota o el error. Con tileset válido marca el panel abierto en la herramienta y dibuja las secciones de capas, pintado, paleta y colisión por tile. |
| `bool retieneFoco() const override` | Devuelve `true`: mientras el panel está desplegado, el objeto conserva la selección ante clics en la escena. |
| `void dibujarTileset(Tilemap * tilemap)` | Dibuja el campo del tileset: una imagen queda en espera para generar el tileset (ajustando el tamaño de tile), un `.json` se valida antes de asignarse. Muestra las dimensiones del tileset válido y un botón para recargarlo y liberar el atlas. |
| `void dibujarImagenPendiente(Tilemap * tilemap)` | Si hay una imagen en espera, pide el ancho y alto del tile y, al confirmar, escribe el tileset JSON junto a la imagen y lo asigna; muestra el error de la última operación si lo hay. |
| `void dibujarCapas(Tilemap * tilemap,HerramientaTilemap * herramienta)` | Dibuja las capas como tarjetas con visibilidad, colisión y botones de subir, bajar y quitar, el control para agregar una capa del tamaño indicado y las propiedades de la capa activa (nombre y su transformación con gizmo), sincronizando la capa con la herramienta. |
| `void dibujarHerramienta(Tilemap * tilemap,HerramientaTilemap & herramienta)` | Dibuja el selector de modo (pincel, borrador, relleno, rectángulo) y el estado del pincel con botones para pausarlo o retomarlo, desactivando el gizmo de capa si está activo. |
| `void dibujarPaleta(Tilemap * tilemap,HerramientaTilemap * herramienta)` | Dibuja la paleta de tiles del atlas como botones de imagen (o numerados sin atlas), marcando los que tienen colisión; al elegir uno lo fija en la herramienta, retoma el pintado y cambia el borrador por pincel. |
| `void dibujarEditorColisionTile(Tilemap * tilemap,HerramientaTilemap * herramienta)` | Edita la colisión del tile elegido: tipo (sin colisión, caja, rectángulo o polígono), ajuste a grilla de cuartos y una vista ampliada interactiva para mover el rectángulo o los vértices; al cambiar, la guarda en el tileset y reconstruye el cuerpo rígido. |
| `void asegurarAtlas(Tilemap * tilemap)` | Carga con stb_image la imagen del tileset como textura del backend si cambió la ruta, liberando la anterior. |
| `void liberarAtlas()` | Destruye la textura del atlas en el backend activo y olvida su ruta. |
| `~SettingsTilemap()` | Libera la textura del atlas de la paleta. |

### [`GUI/ObjetosGUI/Tilemap/SettingsTilemap.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Tilemap/SettingsTilemap.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `void textoError(const char * texto)` | Muestra el texto como campo multilínea seleccionable con el color de error del tema. |
| `bool esTilesetOImagen(const std::string & ruta)` | Devuelve `true` si la ruta es un `.json` o un archivo clasificado como imagen. |

### [`GUI/ObjetosGUI/Tilemap/SettingsTilemapColision.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Tilemap/SettingsTilemapColision.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `float ajustarSnap(float v,bool snap)` | Acota el valor a `[0, 1]` y, si `snap` está activo, lo redondea al cuarto más cercano. |
| `std::vector<PuntoColisionTile> poligonoPorDefecto()` | Devuelve el polígono de colisión por defecto: el cuadrado unitario con vértices `(0,0)`, `(1,0)`, `(1,1)` y `(0,1)`. |

### [`GUI/ObjetosGUI/Transform/RotacionEuler.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Transform/RotacionEuler.h)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `glm::vec3 aEuler(float anguloGrados,const glm::vec3 & eje)` | Convierte una rotación ángulo-eje (en grados) a ángulos de Euler en grados con la convención de `glm::eulerAngles`; un eje o ángulo nulo devuelve `(0, 0, 0)`. |
| `void desdeEuler(const glm::vec3 & eulerGrados,float & anguloGrados,glm::vec3 & eje)` | Convierte ángulos de Euler en grados a ángulo (grados, entre 0 y 180) y eje normalizado; sin rotación deja ángulo 0 y eje Z. |

### [`GUI/ObjetosGUI/Transform/RotacionEuler.cpp`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Transform/RotacionEuler.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `float limpiar(float v)` | Devuelve 0 si el valor absoluto es menor que `1e-4`, y el valor sin cambios en caso contrario. |

### [`GUI/ObjetosGUI/Transform/SettingsTransform.h`](../../FunshiEngineGL/src/GUI/ObjetosGUI/Transform/SettingsTransform.h)

#### `class SettingsTransform`

Panel del Inspector para `Transform`: posición, rotación (en Euler en 3D o solo Z en 2D), escala, congelar hijos y gizmo activo. Las ediciones del transform propio del objeto se registran como un `TransformComando` por arrastre y se sincronizan con la física.

| Función | Descripción |
|---|---|
| `~SettingsTransform() = default` | Destructor por defecto; libera la edición en curso si la hay. |
| `bool editaElObjeto() const` | Devuelve `true` si hay editor y el transform editado es el propio del objeto (no el de un collider u offset), con id mayor que 0. |
| `void empezarEdicion()` | Si edita el transform del objeto y no hay edición en curso, crea un `TransformComando` que captura el estado actual como anterior. |
| `void terminarEdicion()` | Completa la edición en curso con el estado actual del transform y la ejecuta en el gestor de comandos. |
| `explicit SettingsTransform(Transform * componentTransform,GameObject * ownerObject=nullptr)` | Construye el panel para el `Transform` indicado y su objeto dueño opcional, y registra `Transform` como tipo editado. |
| `void setDimension(DimensionProyecto dimension)` | Fija la dimensión del proyecto, que en 2D limita la rotación al eje Z. |
| `void showDataComponent() override` | Dibuja posición, rotación y escala; cada cambio conserva la pose global de los hijos si están congelados, sincroniza el `RigidBody` y abre o cierra la edición deshacible. Muestra la rotación en Euler sin recalcularla mientras no cambie desde fuera, y las casillas de congelar hijos y gizmo activo. Los campos editan copias locales y el `Transform` se escribe solo con sus setters: la posición y la escala se aplican en cuanto el campo cambia, antes de abrir la edición deshacible, y la rotación al aplicar la edición. |
| `void alFijarObjetivo() override` | Si el componente objetivo fijado es un `Transform`, lo toma como transform editado por el panel. |
| `Component * getComponent() override` | Devuelve el `Transform` que edita el panel. |

## GUI/SceneGUI

Interfaces del editor ligadas a la escena: la barra de menú superior con la barra de herramientas, los controles de simulación y la barra de estado (`SceneMenuBarInterface`), la ventana de jerarquía (`SceneSelectedInterface`) con su árbol de objetos reutilizable (`SceneObjectTree`) y el submenú para crear elementos de interfaz de usuario. Incluye reglas puras de selección, iconos y anidamiento del árbol que se pueden usar sin ImGui.

### [`GUI/SceneGUI/FilasJerarquia.h`](../../FunshiEngineGL/src/GUI/SceneGUI/FilasJerarquia.h)

#### `struct FilaJerarquia`

Fila de la jerarquía decidida antes de dibujar: el objeto, la fila de su padre en la misma lista (-1 si el padre es la raíz), la profundidad, si tiene hijos, si está abierta, si el filtro la fuerza abierta y si es la fila que se renombra.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `void aplanarFilasJerarquia(ArbolEnlazado<GameObject * > * arbol,const std::set<int> & abiertos,const std::unordered_set<const GameObject * > * visibles,const std::unordered_set<const GameObject * > & conHijos,const GameObject * renombrando,std::vector<FilaJerarquia> & filas)` | Aplana en preorden las filas que muestra la jerarquía: los hijos de la raíz y, debajo de cada fila abierta (por estar su id en `abiertos` o forzada por el filtro), sus hijos. Con `visibles` (filtro escrito) solo entran esos objetos; `nullptr` muestra todos. La fila de `renombrando` entra aunque el filtro no la muestre y sin sus hijos; un nodo sin objeto no entra ni deja entrar a sus hijos. |

### [`GUI/SceneGUI/FilasJerarquia.cpp`](../../FunshiEngineGL/src/GUI/SceneGUI/FilasJerarquia.cpp)

#### `struct (anónimo)::Aplanador`

Recorrido de `aplanarFilasJerarquia`: guarda los nodos abiertos, el filtro, los objetos con hijos, el objeto que se renombra y la lista de filas que se llena.

| Función | Descripción |
|---|---|
| `void visitar(TNodo<GameObject * > * nodo,int padre,int profundidad)` | Agrega la fila del nodo con su padre y profundidad y, si queda abierta, recorre sus hijos; corta en el objeto que se renombra y en los que el filtro oculta. |

### [`GUI/SceneGUI/IconoObjeto.h`](../../FunshiEngineGL/src/GUI/SceneGUI/IconoObjeto.h)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline const char * const * tiposRepresentativos(int * cantidad)` | Devuelve la lista estática de nombres de tipo de componente que dan su icono a un objeto, ordenada del más representativo al menos (cámara, luz, modelo, sprite, terreno, etc.), y escribe su cantidad en `cantidad` si no es nulo. |
| `template<typename Tiene> std::string tipoParaIcono(Tiene && tiene)` | Devuelve el primer tipo de `tiposRepresentativos` para el que `tiene(tipo)` es verdadero, o una cadena vacía si el objeto no tiene ninguno. |

### [`GUI/SceneGUI/JerarquiaArbol.h`](../../FunshiEngineGL/src/GUI/SceneGUI/JerarquiaArbol.h)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline bool esCandidatoADesanidar(const Entity * objeto,const Entity * raiz)` | Devuelve `true` si el objeto tiene un padre distinto de la raíz, es decir, si moverlo a la raíz cambia su nivel en la jerarquía. |

### [`GUI/SceneGUI/MenuCrearInterfaz.h`](../../FunshiEngineGL/src/GUI/SceneGUI/MenuCrearInterfaz.h)

#### `enum MenuCrearInterfaz::ElementoUI`

Elemento de interfaz que crea el submenú: `Canvas`, `Panel`, `Imagen`, `Texto` o `Boton`.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `void dibujar(EditorController * editor,SceneRegistry * escena,GameObject * padreExplicito=nullptr,bool usarPadreExplicito=false)` | Dibuja el submenú Interfaz dentro de un popup abierto y crea de inmediato el elemento elegido, bajo `padreExplicito` si `usarPadreExplicito` es verdadero. |
| `bool dibujarDiferido(ElementoUI & outElemento)` | Dibuja el submenú Interfaz sin modificar la escena. Devuelve `true` y escribe en `outElemento` el elemento elegido si el usuario seleccionó una opción. |
| `GameObject * crear(EditorController * editor,SceneRegistry * escena,ElementoUI elemento,GameObject * padreExplicito=nullptr,bool usarPadreExplicito=false)` | Crea el elemento dentro del objeto seleccionado (o del padre explícito) si ya está en un `Canvas`; si no, crea también un `Canvas` que lo contiene. Un botón recibe un texto hijo. La creación completa se deshace en un paso; deja el objeto seleccionado y lo devuelve, o `nullptr` si falla. |

### [`GUI/SceneGUI/MenuCrearInterfaz.cpp`](../../FunshiEngineGL/src/GUI/SceneGUI/MenuCrearInterfaz.cpp)

#### `struct MenuCrearInterfaz::dibujarDiferido::Opcion`

Entrada local del submenú Interfaz: el texto localizado y el `ElementoUI` que crea.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::unique_ptr<GameObject> nuevoObjeto(SceneRegistry * escena,const std::string & nombre)` | Crea un objeto simple con el nombre dado mediante `GameObjectFactory`, tomando la raíz de la escena para evitar nombres repetidos. |
| `void agregarRect(GameObject & objeto,float ancho,float alto)` | Agrega al objeto un `RectTransformUI` con el ancho y el alto indicados. |
| `void agregarRectEstirado(GameObject & objeto)` | Agrega al objeto un `RectTransformUI` con anclas de 0 a 1 y tamaño 0, que ocupa el rectángulo completo del padre. |
| `void agregarTexto(GameObject & objeto,const std::string & texto)` | Agrega al objeto un componente `TextoUI` con el texto indicado. |
| `std::unique_ptr<GameObject> armar(SceneRegistry * escena,ElementoUI elemento)` | Construye, sin insertarlo en la escena, el objeto del elemento pedido: un `Canvas`, o un panel, imagen, texto o botón con su `RectTransformUI` de tamaño por defecto y su componente visual. |
| `GameObject * crearConComando(EditorController * editor,SceneRegistry * escena,std::unique_ptr<GameObject> objeto,GameObject * padre)` | Inserta el objeto bajo `padre` ejecutando un `CrearObjetoComando` (deshacible) y devuelve el objeto ya presente en la escena. |

### [`GUI/SceneGUI/SceneMenuBarInterface.h`](../../FunshiEngineGL/src/GUI/SceneGUI/SceneMenuBarInterface.h)

#### `class SceneMenuBarInterface`

Interfaz de las franjas fijas del editor, derivada de `GeneralUserInterface`: la barra de menú principal (Archivo, Editar, Objeto, Ventanas, Gizmo, Android, Ayuda), la barra de herramientas (modo de viewport, herramienta y espacio del gizmo, simulación y espacios de trabajo) y la barra de estado con el último diagnóstico. Las acciones las ejecutan callbacks y eventos del editor; también posee el diálogo de exportación.

| Función | Descripción |
|---|---|
| `void dibujarMenus()` | Dibuja la barra de menú principal (deshabilitada en modo juego) con los menús Archivo (escenas, exportar y ventanas auxiliares), Editar, Objeto, Ventanas (incluidos los paneles de mods), Gizmo, Android y Ayuda, y luego los modales de ayuda. |
| `void dibujarHerramientas()` | Dibuja la barra de herramientas fija bajo el menú: modo de viewport, herramienta y espacio del gizmo (solo en Escena y fuera de juego), botones de simulación y pestañas de espacio de trabajo; después dibuja el diálogo de exportación y lo destruye cuando se cierra. |
| `void dibujarBotonesSimulacion(float alto)` | Dibuja centrados los botones de simulación: Juego y Depuración si no hay simulación, o Pausa/Reanudar, Reset y Terminar con el texto de estado si la hay, e invoca la acción de simulación correspondiente. |
| `void dibujarEspaciosTrabajo()` | Dibuja alineado a la derecha el grupo segmentado de espacios de trabajo (Escena, Animaciones, Sprites, Efectos) e invoca el callback de cambio al elegir otro. |
| `void dibujarBarraEstado()` | Dibuja la barra de estado inferior con el nivel y la primera línea del último diagnóstico, la cantidad de errores y avisos y los cuadros por segundo; un clic en ella abre el registro en la Consola. |
| `void abrirRegistro()` | Publica la apertura de la ventana Consola, selecciona su pestaña Registro y le da el foco. |
| `void dibujarMenuEditar()` | Dibuja el menú Editar con deshacer, rehacer, seleccionar todos los objetos y eliminar selección, mostrando sus atajos y habilitándolos según los callbacks. |
| `void dibujarMenuObjeto()` | Dibuja el menú Objeto con las opciones de crear un objeto simple y una cámara. |
| `void dibujarMenuAyuda()` | Dibuja el menú Ayuda y marca para abrir el modal de atajos de teclado o el de información del motor. |
| `void dibujarVentanasAyuda()` | Abre y dibuja fuera de la barra de menú los modales de ayuda: la tabla de atajos del editor agrupada por categoría y la ventana con versión, copyright y licencia. |
| `std::string textoAtajo(AccionEditor accion) const` | Devuelve el texto de la combinación de teclas asignada a la acción en el mapa de atajos vigente, o una cadena vacía si no hay mapa o atajo. |
| `ImTextureID icono(const char * ruta) const` | Devuelve la textura del icono en la ruta relativa a `GUI-Image`, o `ImTextureID_Invalid` si no hay iconos configurados. |
| `void publicarVentana(const char * nombre,bool abierta)` | Publica en el bus del editor un evento `VentanaEstadoCambio` para abrir o cerrar la ventana indicada. |
| `SceneMenuBarInterface(bool stateGUI)` | Crea la interfaz `MenuBar` con la visibilidad dada, con barra de menú y sin título, colapso ni desplazamiento. |
| `void setActivador(bool * targetBool)` | Fija el puntero al indicador de simulación activa que consultan los botones de simulación. |
| `void setPausa(bool * pausada)` | Fija el puntero al indicador de simulación en pausa. |
| `void setModoJuego(bool * modoJuego)` | Fija el puntero al indicador de modo juego, que deshabilita menús y herramientas. |
| `bool * getActivador()` | Devuelve el puntero al indicador de simulación activa. |
| `void setAccionSimulacion(std::function<void (AccionSimulacion)> accion)` | Fija el callback que ejecuta las acciones de simulación. |
| `void setIconosGUI(IconosGUI * iconos)` | Fija el proveedor de iconos de la interfaz. |
| `void setGizmoGlobal(bool * target)` | Fija el puntero al indicador de espacio global del gizmo; sin él no se muestran el menú Gizmo ni su selector. |
| `void setOperacionGizmo(std::function<OperacionGizmo ()> leer,std::function<void (OperacionGizmo)> fijar)` | Fija las funciones para leer y cambiar la herramienta del gizmo (mover, rotar, escalar). |
| `void setModoViewport(std::function<ModoViewport ()> leer,std::function<void (ModoViewport)> fijar)` | Fija las funciones para leer y cambiar el modo del viewport (selección o paneo). |
| `void setMostrarRegistro(std::function<void ()> mostrar)` | Fija la función que selecciona la pestaña Registro de la Consola. |
| `void setAccionesEditor(AccionesEditor acciones)` | Fija los callbacks de los menús Editar y Objeto. |
| `void setEditorEventBus(EditorEventBus * bus)` | Fija el bus de eventos del editor donde se publican los cambios de ventanas. |
| `void setPanelEscenas(PanelEscenas * panel)` | Fija el panel de escenas que usa el menú Archivo para crear y abrir escenas. |
| `void setDimensionProyecto(bool dosD)` | Indica si el proyecto abierto es 2D. |
| `void setVentanas(const std::map<std::string,bool> & estados)` | Copia el estado abierto o cerrado de cada ventana que muestra el menú Ventanas. |
| `bool actualizarVentana(const std::string & nombre,bool abierta)` | Cambia el estado abierto o cerrado de una ventana que el menú ya conoce sin rearmar el mapa; devuelve `false` si la ventana no está en el mapa. |
| `void setPanelesMods(const std::vector<std::pair<std::string,std::string>> & paneles)` | Copia la lista de paneles aportados por los mods (clave de ventana y etiqueta visible). |
| `const std::vector<std::pair<std::string,std::string>> & panelesMods() const noexcept` | Devuelve la lista de paneles de mods (clave de ventana y etiqueta visible) que muestra el menú. |
| `void setProyectoActual(const std::string & proyecto)` | Fija el proyecto activo y lo propaga al diálogo de exportación si existe. |
| `void setEspacioActivo(EspacioTrabajoEditor espacio)` | Fija el espacio de trabajo que aparece seleccionado. |
| `void setOnCambiarEspacio(std::function<void (EspacioTrabajoEditor)> cb)` | Fija el callback que se invoca al elegir otro espacio de trabajo. |
| `void dibujarPanelSimulacion()` | Dibuja una franja angosta en la parte superior del viewport, por encima del resto de la interfaz, con solo los botones y el estado de la simulación. |
| `const std::string & proyectoActual() const` | Devuelve el nombre del proyecto activo. |
| `void abrirDialogoExportacion()` | Crea el diálogo de exportación con el proyecto activo si no existe y lo marca para mostrarse. |
| `void abrirDialogoExportacionAndroid(bool desplegarEnDispositivo)` | Crea un diálogo de exportación nuevo con Android seleccionado (y, si se pide, despliegue al terminar) y lo marca para mostrarse. |
| `ExportDialog * dialogoExportacion() const` | Devuelve el diálogo de exportación abierto, o `nullptr` si no hay ninguno. |
| `void initGUI() override` | Empuja el identificador de ImGui de esta instancia. |
| `void contentGUI() override` | Dibuja la barra de menú, la barra de herramientas y la barra de estado. |
| `void endGUI() override` | Retira el identificador de ImGui empujado en `initGUI`. |
| `void printGUI() override` | Si la interfaz está visible, ejecuta `initGUI`, `contentGUI` y `endGUI`. |

#### `enum SceneMenuBarInterface::AccionSimulacion`

Acción de simulación que piden los botones: `IniciarDepuracion`, `IniciarJuego`, `Pausa`, `Reset` o `Terminar`.

#### `struct SceneMenuBarInterface::AccionesEditor`

Callbacks de los menús Editar y Objeto: deshacer, rehacer, seleccionar todos los objetos, eliminar la selección, crear objeto o cámara, sus condiciones de habilitación y el proveedor del mapa de atajos para mostrar las teclas.

### [`GUI/SceneGUI/SceneMenuBarInterface.cpp`](../../FunshiEngineGL/src/GUI/SceneGUI/SceneMenuBarInterface.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `static const char * etiquetaVentana(const std::string & nombre)` | Devuelve el nombre visible localizado de las ventanas que se alternan desde el menú Ventanas, o `nullptr` para las demás. |

### [`GUI/SceneGUI/SceneObjectTree.h`](../../FunshiEngineGL/src/GUI/SceneGUI/SceneObjectTree.h)

#### `class SceneObjectTree`

Widget reutilizable que dibuja la jerarquía de la escena dentro de la ventana activa: una fila por `GameObject` con icono, nombre e id, apertura persistente por id, filtro de búsqueda, selección simple, múltiple y por rango, renombrado en línea, menús contextuales, diálogos modales, copiar, cortar y pegar y arrastrar y soltar. Las modificaciones del árbol se aplican mediante comandos deshacibles después del recorrido; se suscribe al `EventBus` para descartar punteros a objetos eliminados. El ancla de la selección por rango, el portapapeles y los objetos del diálogo Eliminar se guardan como `ObjetoHandle` y se resuelven en el registro al usarlos.

| Función | Descripción |
|---|---|
| `SceneObjectTree() = default` | Constructor por defecto: sin escena enlazada. |
| `~SceneObjectTree()` | Cancela la suscripción al bus de eventos. |
| `SceneObjectTree(const SceneObjectTree &) = delete` | Constructor de copia eliminado: `SceneObjectTree` no se puede copiar. |
| `SceneObjectTree & operator =(const SceneObjectTree &) = delete` | Operador de asignación por copia eliminado: `SceneObjectTree` no se puede copiar. |
| `void bindScene(SceneRegistry * value,EditorController * controller,EventBus * bus,bool preservarEstado=false)` | Enlaza el árbol a la escena, el editor y el bus, reinicia su estado (conservando los nodos abiertos si `preservarEstado`) y se suscribe para limpiar referencias al eliminarse objetos o vaciarse la escena. |
| `void setIconosGUI(IconosGUI * iconos)` | Fija el proveedor de iconos de la interfaz. |
| `void setNombreEscena(std::function<std::string ()> nombre)` | Fija la función que da el nombre de la escena abierta para la fila de la raíz. |
| `void setResolutorIconos(const CatalogoIconos * resolutor)` | Fija el catálogo que resuelve el icono de cada fila según el componente principal del objeto. |
| `void setProveedorAtajos(std::function<const MapaAtajosEditor * ()> proveedor)` | Fija la función que devuelve el mapa de atajos vigente, usado para los modificadores de selección múltiple. |
| `void setFiltro(const char * filtro)` | Fija el texto de búsqueda; `nullptr` o vacío muestra todos los objetos. |
| `void draw()` | Dibuja la fila de la escena y el árbol filtrado, resuelve al soltar el ratón la selección simple, alternada o por rango, aplica las operaciones diferidas, atiende los atajos, deselecciona con un clic en el vacío y dibuja los diálogos modales. Las filas visibles se aplanan antes de dibujar con `aplanarFilasJerarquia` y solo se dibujan las que caen en la ventana. |
| `bool sinResultados() const` | Devuelve `true` si el último `draw` con filtro no encontró ningún objeto. |
| `const std::set<int> & nodosAbiertos() const` | Devuelve los ids de los objetos con su nodo abierto. |
| `const std::vector<GameObject * > & ordenVisible() const` | Devuelve en preorden los objetos de las filas visibles del último cuadro (nodos abiertos y filtro), sin la fila que se renombra, aunque estén fuera de la ventana y no se hayan dibujado. |
| `std::size_t filasDibujadas() const` | Devuelve cuántas filas de objetos dibujó el último `draw()`: las que caen en la ventana, la que se renombra, la del menú contextual abierto y la que se arrastra. |
| `void fijarNodosAbiertos(const std::set<int> & ids)` | Reemplaza los ids de nodos abiertos y marca que ImGui debe sincronizar su apertura en el próximo dibujo. |
| `TreeIG::RowResult drawRow(GameObject * object,bool wasOpen)` | Dibuja la fila de un objeto (campo de renombrado en línea si se está editando, o fondo, flecha, icono, nombre e id), registra el clic para la selección, abre el renombrado con doble clic, ofrece el menú contextual y atiende el arrastre de objetos, archivos y componentes, dejando las operaciones diferidas. Devuelve el resultado de la fila para el recorrido. |
| `void dibujarFilas()` | Dibuja las filas aplanadas con `ImGuiListClipper`. La fila que se renombra (más alta) se dibuja aparte entre el tramo de arriba y el de abajo; la del menú contextual abierto en el cuadro anterior y la que se está arrastrando se incluyen aunque queden fuera de la ventana. |
| `void dibujarFila(std::size_t indice)` | Dibuja la fila `indice` con la misma pila de IDs y la misma sangría que tendría dentro de los `TreeNode` abiertos de sus ancestros (por cada ancestro, su id, el id `##fila` y un nivel de sangría) y actualiza los nodos abiertos si el usuario tocó la flecha. |
| `void dibujarFilaEscena()` | Dibuja la fila de la raíz con el nombre de la escena: la selecciona al hacer clic, ofrece un menú para crear objetos, ver propiedades o vaciar la escena y acepta objetos soltados para moverlos al nivel superior. |
| `std::string nombreEscenaVisible() const` | Devuelve el nombre de la escena dado por la función configurada o, si está vacío, el nombre del objeto raíz. |
| `void applyDeferredOperations()` | Aplica tras el recorrido, con comandos deshacibles y agrupados, las operaciones pendientes: reparentar, aplicar un archivo soltado, clonar un componente arrastrado, crear objetos o elementos de interfaz, desanidar a la raíz, vaciar la escena, eliminar y pegar (duplicar y, si se cortó, borrar los originales). |
| `void resetState(bool limpiarNodosAbiertos=true)` | Descarta los punteros y operaciones pendientes, la selección en curso y el portapapeles; si `limpiarNodosAbiertos`, también olvida los nodos abiertos. |
| `void unbind()` | Cancela la suscripción al bus de eventos, si la hay. |
| `void dibujarDialogosModales()` | Dibuja el diálogo activo: cambiar id (positivo, o 0 para la raíz; con un id que ya usa otro objeto el diálogo sigue abierto y muestra el aviso), renombrar, eliminar uno o varios objetos, vaciar la escena o crear un prefab, y al confirmar aplica el cambio o deja la operación diferida. |
| `void manejarAtajos()` | Con la ventana enfocada y sin campo activo, guarda la selección sin descendientes en el portapapeles con Ctrl+C o Ctrl+X y, con Ctrl+V, programa pegarla bajo el objeto seleccionado o en la raíz. |
| `static bool esDescendiente(GameObject * nodo,GameObject * ancestro)` | Devuelve `true` si `ancestro` aparece entre los padres de `nodo`. |
| `static std::vector<ObjetoHandle> handlesDe(const std::vector<GameObject * > & objetos)` | Devuelve los handles de los objetos no nulos, en el mismo orden. |
| `std::vector<GameObject * > resolverObjetos(const std::vector<ObjetoHandle> & handles) const` | Devuelve los objetos de la escena con esos handles, en el mismo orden, omitiendo los que ya no están registrados; sin escena enlazada devuelve una lista vacía. |
| `void prepararFiltro()` | Recorre el árbol una vez por cuadro para anotar los objetos con hijos y, si hay filtro, los visibles (los que coinciden y sus ancestros); marca si no hubo coincidencias. |
| `ImTextureID iconoDe(GameObject * object) const` | Devuelve el icono del objeto según su componente más representativo, o el icono genérico de objeto si el catálogo no da ninguno. |

#### `enum SceneObjectTree::DialogoTipo`

Diálogo modal activo del árbol: `Ninguno`, `CambiarID`, `Renombrar`, `Eliminar`, `CrearPrefab` o `VaciarEscena`.

### [`GUI/SceneGUI/SceneSelectedInterface.h`](../../FunshiEngineGL/src/GUI/SceneGUI/SceneSelectedInterface.h)

#### `class SceneSelectedInterface`

Ventana de jerarquía de la escena (`SelectedObjects`), derivada de `GeneralUserInterface`. Dibuja una barra con botón de crear y buscador y delega el árbol en `SceneObjectTree`; la selección se lee y escribe en el `EditorController`.

| Función | Descripción |
|---|---|
| `void dibujarMenuCrear()` | Dibuja, si está abierto, el popup del botón de crear con las opciones de objeto simple y cámara. |
| `SceneSelectedInterface(bool stateGUI)` | Crea la ventana `SelectedObjects` con la visibilidad dada. |
| `void bindScene(SceneRegistry * value,EditorController * controller,EventBus * bus,bool preservarEstado=false)` | Enlaza la ventana y su árbol a la escena, el editor y el bus; si no se preserva el estado, limpia la selección del editor. |
| `SceneObjectTree & arbolObjetos()` | Devuelve el widget de árbol de la ventana. |
| `void setNombreEscena(std::function<std::string ()> nombre)` | Pasa al árbol la función que da el nombre de la escena. |
| `void setIconosGUI(IconosGUI * iconosG)` | Fija el proveedor de iconos en la ventana y en su árbol. |
| `void setResolutorIconos(const CatalogoIconos * resolutor)` | Pasa al árbol el catálogo de iconos por componente. |
| `void setAccionesCrear(std::function<void ()> objeto,std::function<void ()> camara)` | Fija los callbacks del botón de crear para un objeto simple y una cámara. |
| `void setProveedorAtajos(std::function<const MapaAtajosEditor * ()> proveedor)` | Pasa al árbol la función que devuelve el mapa de atajos vigente. |
| `virtual ArbolEnlazado<GameObject * > * getEntitysTree()` | Devuelve el árbol de objetos de la escena, o `nullptr` si no hay escena. |
| `virtual GameObject * getReturnableEntity()` | Devuelve el objeto seleccionado en el editor, o `nullptr`. |
| `virtual void setReturnableEntity(GameObject * object)` | Selecciona el objeto en el editor. |
| `virtual ListaDE<GameObject * > * getGameObjects()` | Devuelve la lista de objetos de la escena, o `nullptr` si no hay escena. |
| `void initGUI() override` | Aplica el estilo del editor, abre la ventana y empuja el identificador de ImGui de la instancia. |
| `void contentGUI() override` | Dibuja la barra con el botón de crear y el buscador y, en una ventana hija, la caja con el árbol filtrado y un menú contextual para crear un objeto simple (mediante un comando deshacible) o un elemento de interfaz en la raíz. |
| `void endGUI() override` | Retira el identificador de ImGui, cierra la ventana y restaura el estilo. |
| `void printGUI() override` | Si la ventana está visible, ejecuta `initGUI`, `contentGUI` y `endGUI`. |
| `void createGameObject(GameObject * newGameObject)` | Toma la propiedad del objeto crudo y lo crea en la raíz mediante la sobrecarga con `std::unique_ptr`. |
| `void createGameObject(std::unique_ptr<GameObject> object)` | Crea el objeto como hijo de la raíz de la escena a través del editor; no hace nada sin objeto o sin editor. |
| `void addChildGameObject(GameObject * parent,GameObject * object)` | Toma la propiedad del objeto y lo crea como hijo de `parent` a través del editor; sin padre o sin editor el objeto se destruye. |
| `void replaceRootGameObject(GameObject * newRoot)` | Toma la propiedad del objeto, vacía la escena desde el editor y lo instala como nueva raíz. |
| `void clearGameObjects()` | Vacía la escena a través del editor o, sin editor, directamente en el registro. |
| `void refreshGameObjectView()` | Pide a la escena que regenere su vista de objetos. |
| `bool deleteObjectByID(int id)` | Elimina el objeto con ese id a través del editor. Devuelve `true` si se eliminó. |

### [`GUI/SceneGUI/SeleccionArbol.h`](../../FunshiEngineGL/src/GUI/SceneGUI/SeleccionArbol.h)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `template<typename T> T anteriorVisible(const std::vector<T> & ordenVisible,const T & actual,const T & vacio)` | Devuelve el elemento anterior a `actual` en el orden visible: `vacio` si la lista está vacía, el último si `actual` no está y el primero si ya es el primero. |
| `template<typename T> std::vector<T> todosSinRaiz(const std::vector<T> & ordenVisible,const T & raiz,const T & vacio)` | Devuelve los elementos del orden visible excluyendo la raíz y los valores `vacio`. |

## GUI/SimuladorMovil

Simulación de pantallas de dispositivos móviles en la vista de escena del editor. Define perfiles de teléfonos y tablets con su resolución y área segura, calcula la pantalla efectiva según la orientación y dibuja el chasis del dispositivo con la textura de la escena, el área segura y un indicador táctil.

### [`GUI/SimuladorMovil/PerfilDispositivoMovil.h`](../../FunshiEngineGL/src/GUI/SimuladorMovil/PerfilDispositivoMovil.h)

#### `enum OrientacionMovil`

Orientación de la pantalla simulada del teléfono: `Horizontal` o `Vertical`.

#### `struct SafeAreaMovil`

Márgenes de área segura de una pantalla móvil, en píxeles: arriba, abajo, izquierda y derecha.

#### `struct PerfilDispositivoMovil`

Perfil de un dispositivo móvil simulado: identificador, nombre visible, resolución en orientación horizontal, si tiene notch y márgenes de área segura en horizontal.

#### `struct ResolucionMovil`

Resolución en píxeles de la pantalla simulada (ancho y alto) para la orientación elegida.

#### `struct RectPantallaSimulada`

Rectángulo en pantalla donde se dibuja la pantalla simulada: posición, tamaño y escala aplicada respecto de la resolución del dispositivo.

| Función | Descripción |
|---|---|
| `bool valida() const` | Devuelve `true` si el rectángulo tiene ancho y alto mayores que 1 y escala positiva. |

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline const std::array<PerfilDispositivoMovil,5> & perfilesPredefinidos()` | Devuelve la tabla estática de cinco perfiles de dispositivo predefinidos: teléfono 16:9 HD, Google Pixel 8, Samsung Galaxy S24, teléfono 18:9 y tablet 16:10. |
| `inline ResolucionMovil calcularResolucionEfectiva(const PerfilDispositivoMovil & perfil,OrientacionMovil orientacion)` | Devuelve la resolución efectiva del perfil (con un mínimo de 160 píxeles por lado), intercambiando ancho y alto en orientación vertical. |
| `inline SafeAreaMovil calcularSafeAreaEfectiva(const PerfilDispositivoMovil & perfil,OrientacionMovil orientacion)` | Devuelve el área segura efectiva: la del perfil en horizontal; en vertical, el margen del notch pasa al borde superior, se conserva el inferior y los laterales quedan en 0. |
| `inline RectPantallaSimulada ajustarEnContenedor(float panelX,float panelY,float panelW,float panelH,int resW,int resH,float margenBisel=24.0f)` | Calcula el rectángulo centrado donde entra la pantalla de `resW` × `resH` dentro del panel, descontando `margenBisel` en cada borde y conservando la proporción (escala mínima 0.05). Devuelve un rectángulo vacío si la resolución no es positiva. |
| `inline bool mapearPuntoPantalla(float mouseX,float mouseY,const RectPantallaSimulada & rect,int resW,int resH,float & outX,float & outY)` | Convierte la posición del ratón en coordenadas de la pantalla simulada (en píxeles del dispositivo) y las escribe en `outX` y `outY`. Devuelve `false` si el rectángulo no es válido o el punto queda fuera de él. |

### [`GUI/SimuladorMovil/SimuladorTelefonoGUI.h`](../../FunshiEngineGL/src/GUI/SimuladorMovil/SimuladorTelefonoGUI.h)

#### `class SimuladorTelefonoGUI`

Simulador de teléfono de la vista de escena del editor. Guarda si está activo, el perfil de dispositivo (predefinido o personalizado), la orientación y las opciones de área segura e indicador táctil; dibuja la barra de controles, el chasis con la textura de la escena y el indicador táctil, y expone el rectángulo de pantalla para mapear la entrada.

| Función | Descripción |
|---|---|
| `bool activo() const` | Devuelve `true` si la vista de teléfono está activa. |
| `void establecerActivo(bool a)` | Activa o desactiva la vista de teléfono. |
| `void alternar()` | Alterna la vista de teléfono entre activa e inactiva. |
| `OrientacionMovil orientacion() const` | Devuelve la orientación actual de la pantalla simulada. |
| `void alternarOrientacion()` | Alterna la orientación entre horizontal y vertical. |
| `PerfilDispositivoMovil perfilActual() const` | Devuelve el perfil seleccionado; si es el personalizado, construye uno con la resolución elegida acotada a 240–3840 × 240–2160, sin notch y con margen inferior de 16. |
| `ResolucionMovil resolucionActual() const` | Devuelve la resolución efectiva del perfil actual en la orientación actual. |
| `SafeAreaMovil safeAreaActual() const` | Devuelve el área segura efectiva del perfil actual en la orientación actual. |
| `bool mostrarSafeArea() const` | Devuelve `true` si se dibuja el contorno del área segura. |
| `bool simularTactil() const` | Devuelve `true` si se dibuja el indicador táctil sobre la pantalla simulada. |
| `const RectPantallaSimulada & rectPantalla() const` | Devuelve el rectángulo de la pantalla simulada calculado en el último dibujado. |
| `void limpiarRectPantalla()` | Restablece a vacío el rectángulo de la pantalla simulada. |
| `float renderBarraControles(ImTextureID iconoEscritorio=ImTextureID_Invalid,ImTextureID iconoTelefono=ImTextureID_Invalid,OpcionesVistaEscena * opcionesVista=nullptr,bool mallaDisponible=true)` | Dibuja la barra superpuesta de la vista de escena: selector Escritorio/Teléfono, modo Sombreado/Malla (si `mallaDisponible`), interruptores de grilla, gizmos y estadísticas y, con el teléfono activo, selector de dispositivo y resolución personalizada, orientación, área segura, táctil y menú para lanzar el emulador Android o scrcpy. Devuelve la altura consumida. |
| `RectPantallaSimulada dibujarMarcoYTextura(ImDrawList * drawList,ImTextureID texturaEscena,float areaX,float areaY,float areaW,float areaH)` | Dibuja con `drawList` el fondo, el chasis del teléfono con sombra y botones laterales, la textura de la escena con la coordenada V invertida, el notch, la barra de gestos y opcionalmente el área segura. Guarda y devuelve el rectángulo de la pantalla simulada, vacío si el área es demasiado pequeña. |
| `void dibujarIndicadorTactil(ImDrawList * drawList) const` | Dibuja un círculo bajo el cursor si está sobre la pantalla simulada, más grande y resaltado mientras se mantiene pulsado el botón izquierdo; no hace nada si el simulador o la opción táctil están desactivados. |

## GUI/Tema

Tema visual del editor basado en ImGui: escala de la interfaz según el monitor o la preferencia del usuario, carga de las fuentes Noto Sans (regular, negrita y monoespaciada, con japonés fusionado) y aplicación del estilo claro u oscuro con color de acento. También resuelve los colores semánticos de error, aviso, éxito y texto atenuado que usan los paneles.

### [`GUI/Tema/Escala.h`](../../FunshiEngineGL/src/GUI/Tema/Escala.h)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline float px(float pixelesDeDiseno)` | Convierte una medida en píxeles de diseño (pensada para una fuente de 13 px) a píxeles reales, escalándola por el tamaño de fuente actual de ImGui. |
| `inline ImVec2 px(float x,float y)` | Convierte un par de medidas en píxeles de diseño a un `ImVec2` en píxeles reales usando `px(float)` en cada componente. |

### [`GUI/Tema/EscalaInterfaz.h`](../../FunshiEngineGL/src/GUI/Tema/EscalaInterfaz.h)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `void fijarPreferencia(float factor)` | Guarda la preferencia de escala elegida en Opciones: 0 significa automática (la del monitor) y cualquier otro valor es el factor elegido; los negativos se guardan como 0. |
| `float preferencia()` | Devuelve la preferencia de escala guardada (0 indica automática). |
| `void fijarEscalaDelMonitor(float escala)` | Guarda la escala que informa el sistema para el monitor de la ventana; ignora valores no positivos. |
| `float vigente()` | Devuelve la escala en uso: la preferencia del usuario si es positiva o, si no, la del monitor, recortada a [0.5, 4]. |
| `bool tomarCambio()` | Devuelve `true` si la escala vigente cambió desde la última consulta y la registra como informada; se usa para reaplicar el estilo una sola vez fuera de un frame de ImGui. |

### [`GUI/Tema/FuentesEditor.h`](../../FunshiEngineGL/src/GUI/Tema/FuentesEditor.h)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool cargar()` | Carga en el atlas de ImGui Noto Sans regular, negrita y monoespaciada, fusionando a cada una la fuente japonesa, y fija el tamaño base del estilo. Si falta la regular usa la fuente por defecto de ImGui y devuelve `false`; las fuentes opcionales que faltan se informan por `stderr`. |
| `ImFont * negrita()` | Devuelve la fuente Noto Sans negrita o, si no se cargó, la fuente actual de ImGui; nunca devuelve `nullptr` después de `cargar`. |
| `ImFont * monoespaciada()` | Devuelve la fuente Noto Sans Mono usada por la terminal y el editor de código o, si no se cargó, la fuente actual de ImGui; nunca devuelve `nullptr` después de `cargar`. |

### [`GUI/Tema/FuentesEditor.cpp`](../../FunshiEngineGL/src/GUI/Tema/FuentesEditor.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `void cargarBufferJapones(const std::string & ruta)` | Lee en el buffer interno el contenido completo del archivo de fuente japonesa de `ruta`; si la ruta está vacía o la lectura falla, el buffer queda vacío. |
| `void fusionarJapones()` | Fusiona la fuente japonesa almacenada en memoria con la última fuente añadida al atlas de ImGui, sin que el atlas tome la propiedad del buffer; no hace nada si el buffer está vacío. |

### [`GUI/Tema/TemaEditor.h`](../../FunshiEngineGL/src/GUI/Tema/TemaEditor.h)

#### `enum TemaEditor::RolColor`

Colores con significado que piden los paneles en lugar de fijar un `ImVec4`: `Error`, `Aviso`, `Exito` y `Atenuado`. Se resuelven según el tema claro u oscuro y el modo blanco y negro.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `ImVec4 acento(const Apariencia & ap)` | Devuelve el color de acento del perfil siempre opaco; en modo blanco y negro lo devuelve convertido a gris. |
| `void aplicarEstilo(const Apariencia & ap)` | Aplica a ImGui el estilo completo del perfil partiendo del estilo de fábrica: tema claro u oscuro, roles base personalizados, redondeos y espaciados, roles derivados del color de acento (campos, cabeceras, bordes, enlaces y solapas del dock), desaturación en modo blanco y negro y escala vigente de tamaños y fuente. Guarda el perfil como vigente; aplicarlo dos veces con el mismo perfil da el mismo resultado. |
| `void reaplicarEstilo()` | Vuelve a aplicar el último perfil de apariencia con `aplicarEstilo`, por ejemplo al cambiar la escala de la interfaz. |
| `ImVec4 color(RolColor rol,const Apariencia & ap)` | Devuelve el color del rol para el perfil indicado: el color personalizado del perfil si existe o, si no, un tono predefinido oscuro para tema claro o claro para tema oscuro; en modo blanco y negro lo convierte a gris. No requiere un contexto de ImGui. |
| `ImVec4 color(RolColor rol)` | Devuelve el color del rol para el último perfil aplicado con `aplicarEstilo`. |
| `void texto(RolColor rol,const char * formato,...)` | Dibuja texto con formato estilo `printf` usando el color del rol indicado, equivalente a `ImGui::TextColored`. |

### [`GUI/Tema/TemaEditor.cpp`](../../FunshiEngineGL/src/GUI/Tema/TemaEditor.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `ImVec4 conAlpha(const ImVec4 & c,float a)` | Devuelve una copia del color con el canal alfa reemplazado por `a`. |
| `ImVec4 escalar(const ImVec4 & c,float f)` | Devuelve el color con sus componentes RGB multiplicados por `f`, conservando el alfa. |
| `ImVec4 aGris(const ImVec4 & c)` | Devuelve el color convertido a gris según su luminancia, conservando el alfa. |
| `ImVec4 mezclar(const ImVec4 & base,const ImVec4 & con,float t)` | Mezcla linealmente el RGB de `base` hacia el de `con` según `t` (0 devuelve `base` y 1 devuelve `con`) y conserva el alfa de `base`. |
| `ImVec4 aImVec4(const ColorOpcional & c)` | Convierte un `ColorOpcional` en `ImVec4` copiando sus cuatro componentes RGBA. |
| `void pisar(ImGuiStyle & s,const Apariencia & ap,RolTema rol,ImGuiCol col)` | Reemplaza el color `col` del estilo de ImGui por el color del rol `rol` del perfil de apariencia, solo si el usuario lo personalizó. |
| `Apariencia & perfilVigente()` | Devuelve una referencia al último perfil de apariencia aplicado, guardado en una variable estática que consultan los paneles al pedir colores por rol. |

## GUI/Terminal

Ventana Consola del editor. Reúne en dos pestañas el registro del editor (aportado por otra interfaz) y una terminal integrada que ejecuta una shell en el directorio del proyecto mediante `TerminalSession` y `TerminalEmulator`, la dibuja celda a celda con ImGui (incluidos glifos de cajas, bloques y Braille vectoriales) y traduce teclado, ratón y portapapeles a secuencias xterm.

### [`GUI/Terminal/TerminalGlifos.h`](../../FunshiEngineGL/src/GUI/Terminal/TerminalGlifos.h)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline ImU32 colorConEscalaAlfa(ImU32 col,float factor)` | Devuelve el color con su canal alfa multiplicado por `factor` y acotado a [0, 255]. |
| `inline bool dibujarVectorial(ImDrawList * dl,char32_t cp,ImVec2 pos,float w,float h,ImU32 col)` | Dibuja en la celda (`pos`, `w`, `h`) los glifos de Braille (U+2800–U+28FF), elementos de bloque (U+2580–U+259F) y caracteres de cajas (U+2500–U+257F) con primitivas vectoriales alineadas al píxel. Devuelve `false` si el código no pertenece a esos rangos o no está soportado, para que se dibuje como texto. |

### [`GUI/Terminal/TerminalInterface.h`](../../FunshiEngineGL/src/GUI/Terminal/TerminalInterface.h)

#### `class TerminalInterface`

Ventana Consola del editor, derivada de `GeneralUserInterface`. Muestra una pestaña Registro con contenido y barra aportados por callbacks y una pestaña Terminal que lanza una shell en el directorio del proyecto, emula su pantalla con `TerminalEmulator` y gestiona selección, historial, portapapeles, teclado y ratón.

| Función | Descripción |
|---|---|
| `explicit TerminalInterface(bool visible)` | Crea la ventana con la visibilidad indicada, arma la lista de shells disponibles (PowerShell y cmd en Windows; `$SHELL` y shells ejecutables conocidas en otros sistemas) y dimensiona el emulador a 80×24. |
| `void setDirectorioProyecto(const std::string & directorio)` | Si el directorio cambia, lo guarda, detiene la sesión activa y reinicia el foco, la selección y el desplazamiento del historial. |
| `void setContenidoRegistro(std::function<void ()> dibujar)` | Fija la función que dibuja el contenido de la pestaña Registro. |
| `void setBarraRegistro(std::function<void ()> dibujar)` | Fija la función que dibuja los controles del registro en la barra de la Consola. |
| `void mostrarRegistro()` | Hace que la pestaña Registro quede seleccionada en el próximo cuadro. |
| `void contentGUI() override` | Dibuja la pestaña Terminal: barra con proyecto, selector de shell e iniciar, interrumpir o cerrar; ajusta columnas y filas al espacio, procesa la salida de la shell, devuelve sus respuestas y pinta fondos, selección, texto, glifos y cursor. Luego atiende ratón, menú contextual y teclado. |
| `void printGUI() override` | Abre la ventana si está visible, dibuja el selector de pestañas Registro y Terminal con la barra del registro y muestra el contenido de la pestaña elegida; sin contenido de registro muestra siempre la terminal. |
| `void iniciar()` | Inicia la shell elegida en el directorio del proyecto con las dimensiones actuales, reinicia el emulador, el historial y la selección y da el foco a la terminal. Si no hay proyecto o la sesión no arranca, guarda el error. |
| `void limpiarSeleccion()` | Descarta la selección de texto y su estado de arrastre. |
| `void enviarPegadoPortapapeles()` | Envía a la shell el texto del portapapeles con los saltos de línea convertidos a retorno de carro y, si el emulador lo pide, entre marcadores de pegado entre corchetes. |
| `void copiarSeleccionAlPortapapeles() const` | Copia al portapapeles el texto de las celdas seleccionadas, línea por línea y sin espacios finales. |
| `void procesarTecladoTerminal()` | Con la terminal enfocada y sin popups abiertos, captura el teclado y envía a la shell las secuencias de Enter, Tab, Retroceso, Escape, teclas especiales xterm, combinaciones Ctrl y texto UTF-8 (con prefijo ESC para Alt), y atiende copiar y pegar. |
| `void procesarRatonTerminal(const ImVec2 & origen,float anchoCaracter,float altoLinea,bool hovered)` | Convierte la posición del ratón en celda y, si la aplicación de la terminal captura el ratón, le envía clics, arrastres, movimiento y rueda; si no, desplaza el historial con la rueda y gestiona la selección. Un clic fuera quita el foco. |
| `void enviarEventoRaton(int boton,int col1,int fila1,bool presionado,bool movimiento)` | Envía a la shell un evento de ratón con botón, columna y fila (base 1) y modificadores, en formato SGR si el emulador lo pidió o en formato X10 si las coordenadas no superan 223. |
| `const TerminalEmulator::Celda * celdaVisibleEn(unsigned x,unsigned y) const` | Devuelve la celda visible en (`x`, `y`) teniendo en cuenta el desplazamiento por el historial, o `nullptr` si está fuera de rango. |
| `~TerminalInterface()` | Detiene la sesión de la shell. |

### [`GUI/Terminal/TerminalInterface.cpp`](../../FunshiEngineGL/src/GUI/Terminal/TerminalInterface.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::string caracterUtf8(unsigned int caracter)` | Codifica un punto de código Unicode en UTF-8; devuelve una cadena vacía para sustitutos o valores fuera de rango. |
| `void resolverColoresCelda(const TerminalEmulator::Celda & c,ImU32 & fg,ImU32 & bg,bool & pintarBg)` | Calcula los colores de primer plano y fondo de una celda a partir de su color RGB o de la paleta de 256 (con brillo en negrita), aplica vídeo inverso y atenuación, e indica en `pintarBg` si el fondo debe dibujarse. |
| `int codigoModificadorXterm(const ImGuiIO & io)` | Devuelve el código de modificador xterm (1 + Shift·1 + Alt·2 + Ctrl·4) según las teclas pulsadas. |
| `std::string secuenciaEspecialXterm(ImGuiKey tecla,int mod,bool cursorApp)` | Devuelve la secuencia de escape xterm de flechas, Inicio, Fin, Insertar, Suprimir, Re Pág, Av Pág y F1–F12 con el modificador dado, usando el modo de cursor de aplicación si `cursorApp`; cadena vacía para otras teclas. |
| `bool esAsciiSimpleBatch(const std::string & texto)` | Devuelve `true` si el texto es un único carácter ASCII imprimible, apto para agruparse en un tramo de texto. |

## GUI/Widgets

Biblioteca de controles ImGui compartidos por los paneles del editor. Define la paleta de grises derivada del tema, el estilo compacto del Inspector, filas de etiqueta y valor (números, vectores con ejes de colores, deslizadores, colores, combos, texto), cajas plegables de componentes, modales estándar y controles de paneles como pestañas, buscadores, grupos segmentados, filas de listas, migas, tarjetas, menús y filtros de nivel; incluye además las reglas de coincidencia de los buscadores.

### [`GUI/Widgets/Busqueda.h`](../../FunshiEngineGL/src/GUI/Widgets/Busqueda.h)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline char minuscula(char c)` | Devuelve la letra ASCII mayúscula `c` convertida a minúscula; cualquier otro byte, incluidos los de UTF-8, se devuelve sin cambios. |
| `inline bool filtroVacio(const char * filtro)` | Indica si el filtro es nulo, vacío o formado solo por espacios y tabulaciones, en cuyo caso no filtra nada. |
| `inline bool coincide(const char * texto,const char * filtro)` | Indica si `texto` contiene `filtro` sin distinguir mayúsculas ASCII e ignorando los espacios y tabulaciones de los extremos del filtro. Devuelve `true` si el filtro está vacío y `false` si `texto` es nulo. |
| `inline bool coincide(const std::string & texto,const char * filtro)` | Sobrecarga de `coincide` para un `std::string`: aplica la misma búsqueda sobre `texto.c_str()`. |

### [`GUI/Widgets/Widgets.h`](../../FunshiEngineGL/src/GUI/Widgets/Widgets.h)

#### `struct Widgets::Edicion`

Estado de una edición devuelto por los controles: `cambio` (cambió en este cuadro), `empezo` (se activó el campo) y `termino` (se soltó después de cambiar). Permite a los paneles agrupar un arrastre en un solo comando de deshacer.

| Función | Descripción |
|---|---|
| `Edicion & operator \|=(const Edicion & otra)` | Combina otra edición con esta mediante OR lógico campo a campo y devuelve `*this`. |
| `explicit operator bool() const` | Conversión explícita a `bool`: devuelve `cambio`. |

#### `struct Widgets::Paleta`

Grises neutros del editor para ventana, cajas, cabeceras, bordes, campos (normal, bajo el cursor, activo, borde) y botones. Se derivan del tema vigente: grises oscuros con tema oscuro y claros con tema claro.

#### `struct Widgets::CampoObjeto`

Datos de un campo de referencia a un asset u objeto: nombre mostrado, texto para el estado vacío, detalle para el tooltip e icono.

#### `struct Widgets::AccionCampoObjeto`

Acciones detectadas en un campo de referencia: `elegir` (se pulsó el botón de selección) y `doble` (doble clic sobre el campo).

#### `struct Widgets::OpcionesCaja`

Opciones de una caja de componente: icono, puntero a la casilla de activo (`nullptr` sin casilla), si arranca abierta, si se fuerza abierta en este cuadro, si el fondo se estira hasta el final de la ventana y si se omite el menú de tres puntos.

#### `struct Widgets::ResultadoCaja`

Resultado de `comenzarCaja`: si la caja quedó abierta, si se pulsó el menú de tres puntos y si cambió la casilla de activo.

#### `struct Widgets::Segmento`

Segmento de un grupo de botones pegados: icono, texto y tooltip opcionales.

#### `enum Widgets::Nivel`

Nivel de un mensaje para los símbolos y filtros de la consola: `Info`, `Aviso` o `Error`.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::uint64_t contadorEdiciones()` | Devuelve el contador global de ediciones producidas por los controles de `Widgets`; el Inspector lo compara antes y después de dibujar un panel para marcar el objeto como modificado. |
| `void notificarEdicion()` | Incrementa en uno el contador global de ediciones. |
| `void fijarFuenteTitulo(ImFont * fuente)` | Registra la fuente en negrita que usan los títulos de las cajas y tarjetas. |
| `ImFont * fuenteNegrita()` | Devuelve la fuente de títulos registrada o, si no hay ninguna, la fuente actual de ImGui. |
| `Paleta paleta()` | Devuelve la `Paleta` correspondiente al tema actual, con valores fijos distintos para tema oscuro y claro. |
| `void comenzarEstilo()` | Apila los colores de la paleta (fondo de ventana, campos, bordes, botones, separadores, deslizador) y las medidas compactas del Inspector, e incrementa el contador de anidamiento. Debe llamarse antes de `ImGui::Begin` y cerrarse con `terminarEstilo`. |
| `void terminarEstilo()` | Desapila los colores y medidas apilados por `comenzarEstilo` y decrementa el anidamiento; si no hay estilo abierto, no hace nada. |
| `ImVec4 colorBarraFija()` | Devuelve el color de fondo de las franjas fijas (barra de menú y barra de estado): gris oscuro con tema oscuro y gris claro con tema claro. |
| `float anchoModalEstandar()` | Devuelve el ancho estándar de los modales (460 píxeles escalados). |
| `bool comenzarModal(const char * titulo,bool * abierto=nullptr,ImGuiWindowFlags flags=ImGuiWindowFlags_AlwaysAutoResize\|ImGuiWindowFlags_NoSavedSettings,const ImVec2 & tamanoInicial=ImVec2 (0.0f,0.0f))` | Abre un popup modal centrado en el viewport con el estilo del editor. Con `AlwaysAutoResize` fija el ancho (`tamanoInicial.x` o el estándar, hasta el 90 % del viewport) y deja ajustar solo el alto; devuelve `true` si el modal está abierto, y si devuelve `false` ya restauró el estilo. |
| `void terminarModal()` | Cierra el popup modal y desapila el color de fondo y el estilo aplicados por `comenzarModal`. |
| `float ladoIconoCabecera()` | Devuelve el lado de los iconos de cabecera de las cajas: 1,4 veces el tamaño de fuente, redondeado. |
| `ImU32 colorEje(int eje)` | Devuelve el color del eje `eje` (0 = X rojo, 1 = Y verde, 2 = Z azul, acotado a ese rango); en el tema en blanco y negro devuelve tres grises distinguibles. |
| `float bordeDerecho()` | Devuelve la coordenada X en pantalla del borde derecho del contenido disponible (la caja abierta o la ventana). |
| `float anchoEtiqueta()` | Devuelve el ancho de la columna de etiquetas de la fila actual: el 38 % de la fila con un mínimo de 70 píxeles escalados, sin superar la mitad de la fila. |
| `void etiqueta(const char * texto)` | Dibuja la etiqueta de una fila recortada con puntos suspensivos, muestra el texto completo en un tooltip si no entra y deja el cursor en la misma línea al inicio de la columna del valor, alineado a un píxel entero. |
| `float anchoValor()` | Devuelve el ancho desde el cursor hasta el borde derecho, con un mínimo de 1. |
| `Edicion campoFloat(const char * texto,float * valor,float paso=0.05f,float minimo=0.0f,float maximo=0.0f,const char * formato="%.2f")` | Dibuja una fila con etiqueta y un `DragFloat` que ocupa la columna del valor, con el paso, los límites y el formato dados, y devuelve su `Edicion`. |
| `Edicion campoVector(const char * texto,float * valores,int componentes,float paso=0.05f,float minimo=0.0f,float maximo=0.0f,const char * formato="%.2f")` | Dibuja una fila con 1 a 4 componentes flotantes en una sola línea; cada uno lleva una ficha de color con la letra del eje que también se puede arrastrar para cambiar el valor. Con `texto` nulo dibuja solo los valores desde el cursor; devuelve la `Edicion` combinada. |
| `inline Edicion campoVector3(const char * texto,float valores[3],float paso=0.05f,float minimo=0.0f,float maximo=0.0f,const char * formato="%.2f")` | Atajo de `campoVector` con tres componentes (X, Y, Z). |
| `inline Edicion campoVector2(const char * texto,float valores[2],float paso=0.05f,float minimo=0.0f,float maximo=0.0f,const char * formato="%.2f")` | Atajo de `campoVector` con dos componentes (X, Y). |
| `bool casilla(const char * texto,bool * valor)` | Dibuja una fila con etiqueta y una casilla de verificación; devuelve `true` si cambió e incrementa el contador de ediciones. |
| `bool ejesBool(const char * texto,bool * x,bool * y,bool * z)` | Dibuja una fila con tres casillas X, Y y Z; devuelve `true` si cambió alguna e incrementa el contador de ediciones. |
| `Edicion campoEntero(const char * texto,int * valor,float paso=0.1f,int minimo=0,int maximo=0)` | Dibuja una fila con etiqueta y un `DragInt` con el paso y los límites dados, y devuelve su `Edicion`. |
| `Edicion campoDeslizador(const char * texto,float * valor,float minimo,float maximo,const char * formato="%.2f",int banderas=0)` | Dibuja una fila con un deslizador sin texto que ocupa la mayor parte del valor y un campo numérico arrastrable a la derecha, acotado siempre a `[minimo, maximo]`; devuelve la `Edicion` combinada de ambos. |
| `Edicion campoDeslizadorEntero(const char * texto,int * valor,int minimo,int maximo,const char * formato="%d")` | Versión entera de `campoDeslizador`: un `SliderInt` y un `DragInt` acotado a la derecha; devuelve la `Edicion` combinada y notifica las ediciones. |
| `Edicion campoRango(const char * texto,float * minimo,float * maximo,float paso=0.05f,float limiteBajo=0.0f,float limiteAlto=0.0f,const char * formato="%.2f")` | Dibuja una fila con dos campos flotantes, mínimo y máximo, separados por un guion; si el máximo queda por debajo del mínimo lo iguala. Devuelve la `Edicion` combinada. |
| `bool campoCombo(const char * texto,int * actual,const char * const * opciones,int cantidad)` | Dibuja una fila con etiqueta y un desplegable de `cantidad` opciones; devuelve `true` si cambió la selección e incrementa el contador de ediciones. |
| `bool campoTexto(const char * texto,char * buffer,size_t tamano,int banderas=0)` | Dibuja una fila con etiqueta y un `InputText` sobre `buffer` de `tamano` bytes con las banderas dadas; devuelve el resultado de `InputText` e incrementa el contador de ediciones si cambió. |
| `bool campoTextoMultilinea(const char * texto,std::string & valor,float alto=0.0f)` | Dibuja una fila con un campo de texto multilínea sobre `valor` (alto por defecto de 3,5 líneas) usando un búfer temporal con 1024 bytes extra; si cambia, actualiza `valor`, notifica la edición y devuelve `true`. |
| `void barraProgreso(float fraccion,const char * texto=nullptr,float ancho=-1.0f)` | Dibuja una barra de progreso redondeada con fondo de campo, relleno del color de acento según `fraccion` (acotada a [0, 1]), borde y texto centrado opcional; con `ancho` menor o igual a 0 ocupa el ancho disponible. |
| `void nota(const char * formato,...)` | Dibuja texto formateado estilo `printf` en color atenuado y con salto de línea automático. |
| `void notaValor(const char * texto)` | Dibuja texto atenuado que empieza en la columna del valor y se ajusta al borde derecho de la caja. |
| `void textoSeleccionable(const char * id,const std::string & texto,float ancho=-1.0f,bool fondoTransparente=true,const ImVec4 * colorTexto=nullptr)` | Dibuja un `InputText` de solo lectura con una copia de `texto`, opcionalmente sin marco ni fondo y con color de texto propio, y un menú contextual que copia el texto completo al portapapeles. |
| `void textoMultilineaSeleccionable(const char * id,const std::string & texto,const ImVec2 & tamano=ImVec2 (-1.0f,0.0f),bool fondoTransparente=false,const ImVec4 * colorTexto=nullptr,float maxAlto=240.0f)` | Dibuja un campo multilínea de solo lectura con desplazamiento y menú contextual para copiar el texto completo. Si `tamano.y` es menor o igual a 0, estima el alto según las líneas y el ancho disponible, hasta `maxAlto`. |
| `Edicion campoColor(const char * texto,float * rgb,bool conHex=true)` | Dibuja una fila con una muestra de color RGB que abre un selector al pulsarla y, si `conHex`, un editor hexadecimal a su lado; devuelve la `Edicion` combinada. |
| `Edicion campoColor4(const char * texto,float * rgba,bool conHex=true)` | Igual que `campoColor` pero con canal alfa: la muestra deja ver la transparencia y el selector incluye barra de alfa. |
| `int filaBotones(const char * const * textos,int cantidad,bool deshabilitado=false)` | Dibuja `cantidad` botones que se reparten el ancho de la fila alineados a píxeles enteros; devuelve el índice del botón pulsado o -1. Con `deshabilitado` los muestra inactivos. |
| `bool segmentado(const char * const * textos,int cantidad,int * elegido,int columnas=0,float ancho=0.0f)` | Dibuja botones de opción única repartidos en `columnas` (todos en una fila si es 0) sobre `ancho` o el ancho de la fila, resaltando el elegido; devuelve `true` en el cuadro en que se pulsa uno y guarda su índice en `elegido`. |
| `AccionCampoObjeto campoObjeto(const char * texto,const CampoObjeto & campo)` | Dibuja una fila con un campo hundido que muestra el icono y el nombre de la referencia (o el texto vacío en gris) y un botón con símbolo de selección a la derecha. Deja el campo como último ítem para aceptar arrastrar y soltar y devuelve las acciones detectadas. |
| `bool seccion(const char * titulo,bool abiertaPorDefecto=false)` | Abre un subgrupo plegable (`TreeNodeEx`) sin fondo ni borde que ocupa el ancho disponible; devuelve `true` si está abierto, en cuyo caso se cierra con `terminarSeccion`. |
| `void terminarSeccion()` | Cierra el subgrupo abierto por `seccion` con `TreePop`. |
| `bool botonAncho(const char * texto)` | Dibuja un botón centrado de al menos 160 píxeles escalados o el 60 % del ancho disponible; devuelve `true` al pulsarlo. |
| `void bloqueIcono(ImTextureID icono)` | Dibuja un bloque cuadrado del alto de dos filas con fondo de cabecera y el icono centrado, y deja el cursor a su derecha en la primera fila. |
| `ResultadoCaja comenzarCaja(const char * titulo,const char * id,const OpcionesCaja & opciones={})` | Abre una caja de componente: dibuja la cabecera con flecha, icono, casilla opcional, título en negrita y menú, alterna el estado plegado al pulsarla y, si está abierta, aplica sangría y limita la región de trabajo. Deja la cabecera como último ítem y apila el estado (hasta 8 cajas anidadas); siempre se cierra con `terminarCaja`. |
| `void terminarCaja()` | Cierra la última caja abierta: restaura la sangría y la región de trabajo, dibuja en el canal de fondo el cuerpo y el borde con el alto final, fusiona los canales y deja el cursor debajo de la caja. |
| `void comenzarEstiloPestanas()` | Apila los colores y medidas de las pestañas de las ventanas acopladas, sobrescribe los colores de pestaña guardados en cada ventana acoplada y oculta el botón de menú de ventana y la cruz de cierre de la pestaña seleccionada hasta pasar el ratón. |
| `void terminarEstiloPestanas()` | Desapila los colores y medidas de las pestañas y restaura la posición del botón de menú de ventana y el ancho mínimo de la cruz de cierre guardados. |
| `int banderasNodosDock()` | Devuelve las banderas de nodo del DockSpace que acompañan el estilo de pestañas: sin botón de menú de ventana y sin botón de cierre. |
| `void comenzarBarraPanel()` | Dibuja una franja gris de borde a borde en la parte superior de la ventana actual con una línea inferior y centra verticalmente el cursor en ella para los controles de la barra. |
| `void terminarBarraPanel()` | Coloca el cursor debajo de la franja de la barra de panel con un margen adicional. |
| `bool campoBuscar(const char * id,char * buffer,size_t tamano,float ancho=0.0f,const char * pista=nullptr)` | Dibuja un campo de búsqueda con pista en gris y una lupa dibujada a la izquierda; con `ancho` menor o igual a 0 ocupa lo que queda de la fila. Devuelve `true` si cambió el texto. |
| `bool botonMas(const char * id,const char * ayuda=nullptr)` | Dibuja un botón con un signo "+" y una flecha hacia abajo que indica que abre un menú, con tooltip opcional; devuelve `true` al pulsarlo. |
| `bool botonIcono(const char * id,ImTextureID icono,const char * ayuda=nullptr)` | Dibuja un botón cuadrado del alto de una fila con el icono centrado y tooltip opcional; devuelve `true` al pulsarlo. |
| `bool grupoSegmentado(const char * id,const Segmento * segmentos,int cantidad,int * elegido)` | Dibuja un grupo de segmentos de opción única resaltando el elegido; devuelve `true` al pulsar uno distinto del actual y guarda su índice en `elegido`. |
| `float anchoGrupo(const Segmento * segmentos,int cantidad)` | Devuelve el ancho total que ocupa un grupo de segmentos, incluida la separación de un píxel entre ellos. |
| `int grupoInterruptores(const char * id,const Segmento * segmentos,int cantidad,const bool * activos)` | Dibuja un grupo de segmentos que funcionan como interruptores independientes resaltados según `activos`; devuelve el índice del pulsado o -1. |
| `float altoFila()` | Devuelve el alto común de las filas de las listas: el alto de línea más 6 píxeles escalados, redondeado. |
| `void fondoFila(const ImVec2 & minimo,const ImVec2 & maximo,bool seleccionada,bool encima)` | Dibuja el fondo de una fila de lista: acento suave con marca izquierda si está seleccionada, o gris de resaltado si el cursor está encima. |
| `void contenidoFila(const ImVec2 & inicio,float alto,ImTextureID icono,const char * texto,const char * extra,float derecha)` | Dibuja el contenido de una fila de lista: icono pequeño, texto recortado con puntos suspensivos y, opcionalmente, un dato en gris alineado a `derecha`. |
| `int migas(const char * id,const char * const * partes,int cantidad,ImTextureID icono,float ancho)` | Dibuja una ruta como migas dentro de una caja hundida con un icono al principio y flechas entre partes; la última parte va en color normal y las anteriores en gris y se pueden pulsar. Devuelve el índice de la parte pulsada o -1. |
| `void tarjeta(const ImVec2 & minimo,const ImVec2 & maximo,ImTextureID icono,const char * nombre,const char * tipo,bool seleccionada,bool encima,bool abierto=false,bool activo=false)` | Dibuja una tarjeta del panel Contenido con zona de icono, nombre y tipo en gris; resalta el borde si está seleccionada o activa y muestra una marca superior y un punto si el archivo está abierto en el editor. Solo dibuja, sin crear ítems interactivos. |
| `void comenzarEstiloMenus()` | Apila el estilo de los menús desplegables: bordes redondeados, márgenes, fondo y bordes grises y cabeceras grises para la opción abierta. |
| `void terminarEstiloMenus()` | Desapila los colores y medidas apilados por `comenzarEstiloMenus`. |
| `bool opcionMenu(const char * texto,ImTextureID icono=ImTextureID_Invalid,const char * atajo=nullptr,bool marcada=false,bool habilitada=true)` | Dibuja una opción de menú con icono o marca de verificación, texto y atajo en una pastilla gris a la derecha, y la muestra atenuada si está deshabilitada. Devuelve `true` al elegirla estando habilitada. |
| `bool botonPrincipal(const char * texto,const ImVec2 & tamano)` | Dibuja un botón con fondo del color de acento y texto blanco; con ancho 0 ocupa el ancho disponible completo. Devuelve `true` al pulsarlo. |
| `bool filaMenu(const char * id,ImTextureID icono,const char * titulo,const char * descripcion)` | Dibuja una fila grande del menú de inicio a ancho completo con icono, título, descripción en gris y una flecha a la derecha; devuelve `true` al pulsarla. |
| `bool tarjetaOpcion(const char * id,const ImVec2 & tamano,const char * titulo,const char * texto,bool elegida,ImTextureID imagen=ImTextureID_Invalid)` | Dibuja una tarjeta de selección con zona de imagen en la mitad superior, título en negrita y texto ajustado; la elegida lleva borde de acento y una marca de verificación. Devuelve `true` al pulsarla. |
| `ImU32 colorNivel(Nivel nivel)` | Devuelve el color del símbolo de nivel: azul grisáceo para información, ámbar para avisos y rojo para errores. |
| `void simboloNivel(ImDrawList * lista,const ImVec2 & centro,Nivel nivel,float radio)` | Dibuja en `lista` un círculo del color del nivel con su letra (`i`, `!` o `x`) centrada. |
| `ImU32 colorTextoNivel(Nivel nivel)` | Devuelve el color de texto de un mensaje según su nivel: tonos rojizos para errores, ámbar para avisos (distintos en tema oscuro y claro) y el color normal para información. |
| `int filtrosNivel(const char * id,const int * cantidades,const bool * activos)` | Dibuja tres botones pegados (información, avisos y errores) con su símbolo y la cantidad de `cantidades`, atenuando los inactivos; devuelve el índice del pulsado o -1. |
| `void insigniaCantidad(ImDrawList * lista,float derecha,float centroY,int cantidad)` | Dibuja en `lista` una insignia redondeada con el número `cantidad`, alineada a la derecha en `derecha` y centrada verticalmente en `centroY`. |

### [`GUI/Widgets/Widgets.cpp`](../../FunshiEngineGL/src/GUI/Widgets/Widgets.cpp)

#### `struct Widgets::(anónimo)::Colores`

Colores ya convertidos a `ImU32` que usan las cajas de componentes: cuerpo, cabecera, cabecera bajo el cursor, borde, texto y texto atenuado.

#### `struct Widgets::(anónimo)::EstadoCaja`

Estado de una caja abierta en la pila de cajas: divisor de la lista de dibujo en dos canales (contenido y fondo), posición de inicio, borde derecho, fin de la cabecera, si está abierta o se estira hasta abajo y los límites de la región de trabajo que se restauran al cerrarla.

#### `struct Widgets::comenzarEstilo::Par`

Par local de `comenzarEstilo` que asocia un rol de color de ImGui con el color de la paleta que se apila para él.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `ImVec4 gris(float v)` | Devuelve un `ImVec4` gris opaco con los tres canales iguales a `v`. |
| `bool temaOscuro()` | Indica si el tema vigente es oscuro, es decir, si la luminancia del color de texto de ImGui supera 0,5. |
| `Colores colores()` | Construye los `Colores` de las cajas a partir de la `Paleta` actual y de los colores de texto del estilo de ImGui. |
| `bool temaEnGrises()` | Indica si el tema está en blanco y negro, comprobando que los canales del color `CheckMark` sean prácticamente iguales. |
| `float redondeo()` | Devuelve el radio de redondeo de las cajas (4 píxeles escalados). |
| `float margenCaja()` | Devuelve el margen lateral interior de las cajas (8 píxeles escalados). |
| `float margenArribaCaja()` | Devuelve el margen entre la cabecera y el contenido de una caja (5 píxeles escalados). |
| `Edicion edicionDeArrastre(ImGuiID id,bool cambio)` | Construye la `Edicion` de un control que no es un campo de ImGui (las fichas de eje): marca el cambio en el almacenamiento de estado con `id`, incrementa el contador global de ediciones y reporta `termino` al desactivarse si hubo cambios durante el arrastre. |
| `Edicion edicionDelItem(bool cambio)` | Construye la `Edicion` del último ítem de ImGui: incrementa el contador global si hubo `cambio` y toma `empezo` de `IsItemActivated` y `termino` de `IsItemDeactivatedAfterEdit`. |

### [`GUI/Widgets/WidgetsModales.cpp`](../../FunshiEngineGL/src/GUI/Widgets/WidgetsModales.cpp)

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool esTemaOscuro()` | Indica si el tema vigente es oscuro según la luminancia del color de texto de ImGui. |
| `Edicion edicionControl(bool cambio)` | Construye la `Edicion` del último ítem de ImGui y llama a `notificarEdicion` si hubo cambio. |

### [`GUI/Widgets/WidgetsPanel.cpp`](../../FunshiEngineGL/src/GUI/Widgets/WidgetsPanel.cpp)

#### `struct Widgets::(anónimo)::EstiloGuardado`

Valores del estilo global que `comenzarEstiloPestanas` modifica fuera de la pila de ImGui (posición del botón de menú de ventana y ancho mínimo de la cruz de cierre) y que `terminarEstiloPestanas` restaura.

#### Funciones libres e internas

| Función | Descripción |
|---|---|
| `ImVec4 gris(float v,float a=1.0f)` | Devuelve un `ImVec4` gris con los tres canales iguales a `v` y opacidad `a`. |
| `ImVec4 acento(float alfa)` | Devuelve el color de acento del tema (el de `CheckMark`) con la opacidad `alfa`. |
| `ImU32 u32(const ImVec4 & c)` | Convierte un `ImVec4` a `ImU32` aplicando el alfa global del estilo. |
| `float redondeoControl()` | Devuelve el radio de redondeo de los controles de los paneles (3 píxeles escalados). |
| `float anchoSegmento(const Segmento & s)` | Calcula el ancho de un segmento según su texto e icono y el relleno del marco; un segmento sin texto tiene como mínimo el alto de fila más 6 píxeles escalados. |
| `template<typename Activo> int dibujarSegmentos(const char * id,const Segmento * segmentos,int cantidad,Activo && activo)` | Dibuja una fila de segmentos pegados con botones invisibles, fondo de acento para los que `activo(i)` marca, icono, texto, tooltip y borde común; devuelve el índice del segmento pulsado o -1. |
