# Referencia de API — Configuracion

**Español** · [English](Configuracion.en.md) · [Português](Configuracion.pt.md) · [Русский](Configuracion.ru.md) · [Deutsch](Configuracion.de.md) · [日本語](Configuracion.ja.md)

Configuración persistente del editor y gestión de proyectos en disco. Resuelve la raíz de datos `FunshiEngine-DATA` y las rutas de cada proyecto, lee y escribe en JSON la configuración general y la de proyecto (apariencia, atajos de teclado, rendimiento, temas, aplicaciones externas por extensión) y mantiene el registro de proyectos, los archivos `.fnep`, la importación de proyectos y la publicación de la ubicación del motor para otras herramientas.

Cada archivo de `FunshiEngineGL/src/` aparece con sus clases, structs, uniones y enums; debajo de cada tipo, una tabla con todas sus funciones miembro. Las funciones que no pertenecen a un tipo (libres, de un namespace o internas del archivo) se listan al final de cada archivo.

## [`Configuracion/Apariencia.h`](../../FunshiEngineGL/src/Configuracion/Apariencia.h)

### `enum RolTema`

Enumeración de los roles de color de la interfaz que el usuario puede personalizar: `FondoVentana`, `FondoPanel`, `FondoPopup`, `Texto`, `TextoAtenuado`, `Borde`, `BarraMenu`, `BarraTitulo` y `Campo`. `Count` indica la cantidad de roles y define el tamaño de `Apariencia::roles`.

### `enum RolEstado`

Enumeración de los colores de estado de la interfaz: `Error`, `Aviso`, `Exito` y `Atenuado`; `Count` da la cantidad e indexa `Apariencia::estados`.

### `enum SkyboxPreset`

Enumeración de los presets procedurales del skybox del viewport: `Personalizado` (usa los colores de fondo definidos por el usuario), `DiaDespejado`, `Atardecer`, `NocheEstrellada`, `Nublado` y `Estudio`. Sus valores enteros se persisten en la configuración.

### `struct ColorOpcional`

Color RGBA que puede estar personalizado o no. Cuando `personalizado` es falso el valor de `rgba` se ignora y quien lo consume usa el color del tema; lo usan los roles, estados, resaltado y marcadores de `Apariencia`.

| Función | Descripción |
|---|---|
| `void fijar(float r,float g,float b,float a=1.0f)` | Marca el color como personalizado y asigna los componentes `r`, `g`, `b` y `a` (alfa 1 por defecto). |
| `void restablecer()` | Restablece el color al estado inicial: no personalizado y RGBA (0, 0, 0, 1). |

### `struct Apariencia`

Perfil de apariencia del editor: tema claro u oscuro, modo blanco y negro, color de acento, colores del cielo del viewport o preset de skybox, radio del difuminado del piso, color del wireframe de colliders y colores personalizables por rol, estado, resaltado y marcadores de luces y cámaras. Se guarda en la configuración general y lo consumen el tema de ImGui y el render del viewport a través de `AparienciaUtil`.

| Función | Descripción |
|---|---|
| `ColorOpcional & rol(RolTema r)` | Devuelve una referencia modificable al color personalizable del rol `r`. |
| `const ColorOpcional & rol(RolTema r) const` | Devuelve una referencia constante al color personalizable del rol `r`. |
| `ColorOpcional & estado(RolEstado e)` | Devuelve una referencia modificable al color del estado `e`. |
| `const ColorOpcional & estado(RolEstado e) const` | Devuelve una referencia constante al color del estado `e`. |
| `void restablecer()` | Restablece el perfil completo a los valores por defecto de `Apariencia`. |

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline bool operator ==(const ColorOpcional & a,const ColorOpcional & b)` | Compara dos `ColorOpcional`: son iguales si ambos no están personalizados, o si ambos lo están y tienen los cuatro componentes idénticos. |
| `inline bool operator !=(const ColorOpcional & a,const ColorOpcional & b)` | Devuelve la negación de `operator==` entre dos `ColorOpcional`. |
| `inline bool operator ==(const Apariencia & a,const Apariencia & b)` | Compara dos perfiles de apariencia campo por campo: acento, fondos, color de collider, roles, estados, banderas de tema, preset de skybox, radio de difuminado, resaltado y marcadores. |
| `inline bool operator !=(const Apariencia & a,const Apariencia & b)` | Devuelve la negación de `operator==` entre dos `Apariencia`. |
| `inline float luminancia(float r,float g,float b)` | Devuelve la luminancia lineal de un color RGB con los coeficientes 0.2126, 0.7152 y 0.0722. |
| `inline void aGris(const float in[3],float out[3])` | Convierte el color `in` a gris escribiendo su luminancia en los tres componentes de `out`. |
| `inline bool esSkyboxPresetValido(int valor)` | Devuelve `true` si `valor` está en el rango de presets de skybox válidos. |
| `inline SkyboxPreset skyboxPresetDesdeEntero(int valor)` | Convierte un entero en `SkyboxPreset`; devuelve `Personalizado` si el valor está fuera de rango. |
| `inline const char * claveSkyboxPreset(SkyboxPreset p)` | Devuelve la clave de texto de un preset de skybox (`"personalizado"`, `"dia_despejado"`, `"atardecer"`, `"noche_estrellada"`, `"nublado"` o `"estudio"`) usada al serializar. |
| `inline SkyboxPreset skyboxPresetDesdeClave(const char * clave)` | Convierte una clave de texto en `SkyboxPreset`; devuelve `Personalizado` si la clave es nula o no se reconoce. |
| `inline SkyboxPreset skyboxPresetEfectivo(const Apariencia & ap)` | Devuelve el preset de skybox que se aplica realmente: `Personalizado` si el modo blanco y negro está activo, o el preset guardado validado en caso contrario. |
| `inline void fondoEfectivoSuperior(const Apariencia & ap,float out[3])` | Escribe en `out` el color de la parte superior del cielo: blanco o negro según el tema en modo blanco y negro, el color fijo del preset activo o `fondoSuperior` si el preset es `Personalizado`. |
| `inline void fondoEfectivoInferior(const Apariencia & ap,float out[3])` | Escribe en `out` el color de la parte inferior del cielo: blanco o negro según el tema en modo blanco y negro, el color fijo del preset activo o `fondoInferior` si el preset es `Personalizado`. |
| `inline void fondoEfectivo(const Apariencia & ap,float out[3])` | Escribe en `out` el promedio de los colores efectivos superior e inferior del cielo, usado como color de fondo único. |
| `inline void colorColliderEfectivo(const Apariencia & ap,bool colorPersonalizado,const float colorPropio[4],float out[4])` | Escribe en `out` el color del wireframe de un collider: usa `colorPropio` si `colorPersonalizado` es verdadero y no es nulo, o el color global del perfil; en modo blanco y negro fuerza el RGB a negro (tema claro) o blanco (tema oscuro) conservando el alfa. |
| `inline void colorColliderEfectivo(const Apariencia & ap,float out[4])` | Escribe en `out` el color global del wireframe de colliders, sin color propio del componente. |
| `inline void grillaEfectiva(const Apariencia & ap,const float componente[3],float out[3])` | Escribe en `out` el color de la grilla: el `componente` recibido o, en modo blanco y negro, negro con tema claro y blanco con tema oscuro. |
| `inline void ejeContraste(const float base[3],const float grilla[3],float out[3])` | Ajusta el color de un eje para que su luminancia difiera de la de la grilla al menos `kContrasteEjeMin`, escalando `base` hacia más oscuro o más claro (factor máximo 3, componentes recortados a 1). Si ya hay contraste suficiente o la base es negra, copia `base` sin cambios. |
| `inline const char * claveRolTema(RolTema r)` | Devuelve la clave JSON de un rol de tema (por ejemplo `"fondoVentana"` o `"texto"`); devuelve una cadena vacía para `Count`. |
| `inline const char * claveRolEstado(RolEstado e)` | Devuelve la clave JSON de un rol de estado (`"error"`, `"aviso"`, `"exito"` o `"atenuado"`); devuelve una cadena vacía para `Count`. |
| `inline float luminanciaRelativa(const float c[3])` | Calcula la luminancia relativa sRGB de un color según WCAG: recorta cada componente a [0, 1], lo linealiza y aplica los coeficientes 0.2126, 0.7152 y 0.0722. |
| `inline float contraste(const float a[3],const float b[3])` | Devuelve la relación de contraste WCAG entre dos colores, `(L1 + 0.05) / (L2 + 0.05)` con L1 la luminancia relativa mayor; el resultado está entre 1 y 21. |
| `inline void resaltadoEfectivo(const Apariencia & ap,float out[3])` | Escribe en `out` el color de resaltado de la selección: el color personalizado de `resaltado` o, si no lo está, el acento; en modo blanco y negro usa negro con tema claro y blanco con tema oscuro. |
| `inline void marcadorEfectivo(const Apariencia & ap,const ColorOpcional & c,const float porDefecto[3],float out[3])` | Escribe en `out` el color de un marcador del viewport (luz o cámara): el de `c` si está personalizado o `porDefecto` en caso contrario; en modo blanco y negro lo convierte a gris por luminancia. |

## [`Configuracion/AppsPorExtension.h`](../../FunshiEngineGL/src/Configuracion/AppsPorExtension.h)

### `struct AppsPorExtension::detalle::Cache`

Caché en memoria del mapa extensión → aplicación leído de disco. Guarda la ruta, si el archivo existía, su fecha de modificación, el mapa y si la entrada es válida.

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline std::string rutaPorDefecto()` | Devuelve la ruta del archivo `AppsPorExtension.json`, ubicado en la misma carpeta que la configuración general. |
| `inline std::string normalizarExtension(std::string ext)` | Normaliza una extensión: quita espacios en los extremos, antepone un punto si falta y la pasa a minúsculas. Devuelve una cadena vacía si la entrada solo tenía espacios. |
| `inline std::string recortar(std::string s)` | Devuelve la cadena sin espacios en blanco al principio ni al final. |
| `inline std::string nombreLegible(const std::string & comandoApp)` | Devuelve el nombre de archivo del comando de una aplicación externa (la última componente de la ruta) para mostrarlo en la interfaz; si no hay componente de archivo devuelve el comando recortado, y vacío si el comando está vacío. |
| `inline std::mutex & mutexCache()` | Devuelve el mutex estático que protege el acceso a la caché del mapa de aplicaciones. |
| `inline Cache & cache()` | Devuelve la instancia estática única de la caché del mapa de aplicaciones. |
| `inline std::string resolverRuta(const std::string & ruta)` | Devuelve `ruta`, o la ruta por defecto de `AppsPorExtension.json` si está vacía. |
| `inline std::map<std::string,std::string> cargarSinCache(const std::string & ruta)` | Lee el JSON de `ruta` sin usar la caché y devuelve el mapa de extensiones normalizadas a comandos; acepta las entradas bajo la clave `"apps"` o en la raíz, e ignora valores que no sean texto o queden vacíos. |
| `inline std::map<std::string,std::string> leerTodos(const std::string & rutaArchivo={})` | Devuelve el mapa completo extensión → comando de aplicación. Reutiliza la caché si la ruta, la existencia del archivo y su fecha de modificación no cambiaron; si no, recarga desde disco. Toma el mutex de la caché. |
| `inline std::string obtener(const std::string & extension,const std::string & rutaArchivo={})` | Devuelve el comando de aplicación externa asignado a `extension` (normalizada), o una cadena vacía si no hay ninguno, en cuyo caso el archivo se abre con el editor de texto del motor. |
| `inline void guardarMapa(const std::map<std::string,std::string> & mapa,const std::string & rutaArchivo={})` | Escribe el mapa normalizado en disco con el formato `{"version": 1, "apps": {...}}` mediante `ConfigPersistence::escribirJson` y actualiza la caché con el mapa y la nueva fecha de modificación bajo el mutex. |
| `inline void establecer(const std::string & extension,const std::string & comandoApp,const std::string & rutaArchivo={})` | Asigna `comandoApp` a la extensión indicada y guarda el mapa en disco; si el comando queda vacío elimina la entrada. No hace nada si la extensión es vacía. |
| `inline void quitar(const std::string & extension,const std::string & rutaArchivo={})` | Elimina la aplicación asignada a la extensión y guarda el mapa; equivale a `establecer` con un comando vacío. |
| `inline void invalidarCache()` | Vacía la caché del mapa de aplicaciones bajo el mutex, de modo que la próxima lectura vuelva a leer el archivo. |

## [`Configuracion/AtajosTecladoEditor.h`](../../FunshiEngineGL/src/Configuracion/AtajosTecladoEditor.h)

### `enum AccionEditor`

Enumeración de las acciones del editor que se pueden asignar a un atajo de teclado: movimiento de la cámara, captura del cursor, guardar, deshacer y rehacer, selección, mostrar u ocultar la interfaz, control de la simulación, modos del gizmo y guías de eje. `Total` da la cantidad de acciones e indexa los arreglos de combinaciones y metadatos.

### `enum CategoriaAtajoEditor`

Enumeración de las categorías en que se agrupan los atajos del editor en la interfaz de configuración: `Navegacion`, `Edicion`, `Interfaz`, `Simulacion` y `Gizmo`.

### `struct CombinacionTecla`

Combinación de teclado asignada a una acción: nombre canónico de la tecla en formato GLFW sin prefijo (por ejemplo `"W"`, `"SPACE"`, `"F5"`, `"D1"`) y los modificadores Ctrl, Shift y Alt. Una combinación sin tecla y sin modificadores está vacía.

| Función | Descripción |
|---|---|
| `bool tieneModificadores() const` | Devuelve `true` si la combinación incluye al menos uno de los modificadores Ctrl, Shift o Alt. |
| `bool vacia() const` | Devuelve `true` si la combinación no tiene tecla ni modificadores, es decir, si la acción está sin asignar. |
| `bool operator ==(const CombinacionTecla & o) const` | Devuelve `true` si ambas combinaciones tienen la misma tecla y los mismos modificadores. |
| `bool operator !=(const CombinacionTecla & o) const` | Devuelve la negación de `operator==` entre dos combinaciones. |
| `std::string formatear() const` | Devuelve el texto legible de la combinación, por ejemplo `"Ctrl+Shift+S"`; las teclas numéricas `D0`–`D9` se muestran como su dígito, una combinación solo de modificadores omite el `+` final y una vacía devuelve `"Sin asignar"`. |

### `struct MetadatoAccionEditor`

Metadatos estáticos de una acción del editor: clave JSON, etiqueta para la interfaz, categoría, combinación por defecto, si es un movimiento continuo (sin modificadores, se evalúa mientras la tecla está pulsada) y si se dispara solo con modificadores.

### `class MapaAtajosEditor`

Mapa de atajos del editor: guarda una `CombinacionTecla` por cada `AccionEditor` y ofrece la tabla de nombres y códigos de teclas GLFW, los metadatos de cada acción, valores por defecto para proyectos 3D y 2D, consultas de coincidencia con eventos de teclado y detección de conflictos.

| Función | Descripción |
|---|---|
| `MapaAtajosEditor()` | Constructor: inicializa todas las acciones con sus combinaciones por defecto de modo 3D. |
| `static inline const std::array<std::pair<const char *,int>,85> & tablaTeclas()` | Devuelve la tabla estática de 85 pares nombre canónico → código de tecla GLFW (letras, dígitos `D0`–`D9`, signos, teclas de navegación, F1–F12, teclado numérico y `LEFT_SHIFT`). |
| `static inline std::string normalizarNombre(const std::string & raw)` | Pasa el nombre de tecla a mayúsculas y convierte un dígito suelto en su forma canónica con prefijo `D` (por ejemplo `"1"` → `"D1"`). |
| `static inline int codigoDeNombre(const std::string & nombre)` | Devuelve el código GLFW correspondiente al nombre de tecla normalizado, incluyendo Shift, Control y Alt de ambos lados; devuelve -1 si el nombre está vacío o no se reconoce. |
| `static inline std::string nombreDeCodigo(int codigo)` | Devuelve el nombre canónico de un código de tecla GLFW, incluyendo los modificadores derechos y de control o alt; devuelve una cadena vacía si el código no está en la tabla. |
| `static inline bool esModificadorPuro(int codigo)` | Devuelve `true` si el código GLFW corresponde a una tecla modificadora (Shift, Control, Alt o Super, izquierda o derecha; códigos 340 a 347). |
| `static inline const char * nombreCategoria(CategoriaAtajoEditor cat)` | Devuelve el nombre visible de una categoría de atajos; `Gizmo` se muestra como `"Gizmo y guias"` y un valor desconocido como `"General"`. |
| `static inline const std::array<MetadatoAccionEditor,kTotalAccionesEditor> & metadatos()` | Devuelve la tabla estática de metadatos de todas las acciones del editor, con su clave JSON, etiqueta, categoría y combinación por defecto (por ejemplo WASD para la cámara, Ctrl+S para guardar y F5–F7 para la simulación). |
| `static inline const MetadatoAccionEditor & metadato(AccionEditor accion)` | Devuelve los metadatos de la acción indicada. |
| `static inline bool accionPorClaveJson(const std::string & clave,AccionEditor & out)` | Busca la acción cuya clave JSON coincide con `clave` y la escribe en `out`. Devuelve `false` si no existe ninguna. |
| `static inline MapaAtajosEditor porDefecto3D()` | Devuelve un mapa con las combinaciones por defecto para proyectos 3D. |
| `static inline MapaAtajosEditor porDefecto2D()` | Devuelve un mapa con las combinaciones por defecto para proyectos 2D, en el que adelante y atrás usan Espacio y Shift izquierdo, y subir y bajar usan W y S. |
| `void restablecer(bool modo2D=false)` | Restablece todas las acciones a su combinación por defecto, en variante 2D si `modo2D` es verdadero. |
| `void restablecerAccion(AccionEditor accion,bool modo2D=false)` | Restablece una acción a su combinación por defecto; en modo 2D intercambia las teclas de adelante/atrás y subir/bajar de la cámara. |
| `const CombinacionTecla & obtener(AccionEditor accion) const` | Devuelve la combinación asignada a la acción. |
| `void establecer(AccionEditor accion,CombinacionTecla combinacion)` | Asigna una combinación a una acción aplicando sus restricciones: en acciones solo de modificadores descarta la tecla, normaliza el nombre de tecla, ignora la asignación si la tecla no se reconoce, borra los modificadores si la tecla queda vacía y en movimientos continuos los descarta siempre. |
| `bool coincide(AccionEditor accion,int codigoGlfw,int modsGlfw) const` | Devuelve `true` si el código de tecla y la máscara de modificadores de un evento GLFW coinciden exactamente con la combinación de la acción; devuelve `false` si la acción no tiene tecla. |
| `bool coincideModificadores(AccionEditor accion,bool ctrl,bool shift,bool alt) const` | Devuelve `true` si la acción está asignada solo a modificadores y el estado Ctrl, Shift y Alt recibido coincide exactamente con ellos. |
| `bool coincideModificadoresGlfw(AccionEditor accion,int modsGlfw) const` | Igual que `coincideModificadores`, pero toma la máscara de modificadores GLFW (`0x1` Shift, `0x2` Ctrl, `0x4` Alt). |
| `bool coincideTecla(AccionEditor accion,int codigoGlfw) const` | Devuelve `true` si el código de tecla GLFW coincide con la tecla de la acción, sin comparar modificadores; se usa para acciones de movimiento continuo. |
| `std::vector<AccionEditor> conflictosPara(AccionEditor accion) const` | Devuelve las demás acciones que tienen exactamente la misma combinación que `accion`; la lista queda vacía si la acción no está asignada. |
| `bool operator ==(const MapaAtajosEditor & o) const` | Devuelve `true` si ambos mapas tienen las mismas combinaciones para todas las acciones. |
| `bool operator !=(const MapaAtajosEditor & o) const` | Devuelve la negación de `operator==` entre dos mapas de atajos. |

### `struct GestorPerfilesAtajosEditor`

Gestor de perfiles de atajos del editor: contiene los perfiles globales 3D y 2D, perfiles personalizados por nombre y la asignación de perfil a cada proyecto. Resuelve el mapa activo según el proyecto y su dimensión, y se persiste dentro de la configuración del editor.

| Función | Descripción |
|---|---|
| `static inline bool esReservado(const std::string & id)` | Devuelve `true` si el identificador está reservado: vacío, `"__global_3d__"`, `"__global_2d__"` o `"__auto__"`. |
| `void restablecer()` | Restablece los perfiles globales a sus valores por defecto y elimina los perfiles personalizados y las asignaciones por proyecto. |
| `const MapaAtajosEditor & resolverParaProyecto(const std::string & nombreProyecto,bool esProyecto2D) const` | Devuelve el mapa de atajos que corresponde al proyecto: el perfil asignado si existe; si no hay asignación válida, el global 2D o 3D según `esProyecto2D`. |
| `std::string perfilAsignadoA(const std::string & nombreProyecto) const` | Devuelve el identificador del perfil asignado al proyecto, o una cadena vacía si no tiene asignación, está en automático o el perfil personalizado asignado no existe. |
| `void asignarPerfilAProyecto(const std::string & nombreProyecto,const std::string & perfilId)` | Asigna un perfil a un proyecto si el perfil es global o un personalizado existente; con identificador vacío o `"__auto__"` elimina la asignación para que se use el perfil automático. |
| `bool crearPerfil(const std::string & nombre,const MapaAtajosEditor & base)` | Crea un perfil personalizado con el nombre y el mapa base indicados. Devuelve `false` si el nombre está reservado o ya existe. |
| `std::string crearOAsignarPerfilParaProyecto(const std::string & nombreProyecto,bool esProyecto2D)` | Garantiza que el proyecto tenga un perfil propio llamado `"Proyecto: <nombre>"`, creándolo como copia del mapa que se resuelve actualmente si no existe, y lo asigna al proyecto. Devuelve el nombre del perfil o una cadena vacía si el nombre del proyecto está vacío. |
| `bool eliminarPerfil(const std::string & nombre)` | Elimina un perfil personalizado y quita las asignaciones de proyectos que lo usaban. Devuelve `false` si el nombre está reservado o no existe. |
| `MapaAtajosEditor * obtenerMutable(const std::string & perfilId)` | Devuelve un puntero modificable al perfil indicado (global o personalizado), o `nullptr` si no existe. |
| `const MapaAtajosEditor & obtener(const std::string & perfilId,bool fallback2D=false) const` | Devuelve el perfil indicado; si no existe, devuelve el global 2D o 3D según `fallback2D`. |
| `void renombrarProyecto(const std::string & anterior,const std::string & nuevo)` | Traslada la asignación de perfil de un proyecto renombrado a su nombre nuevo; si el proyecto usaba su perfil automático `"Proyecto: <anterior>"` y el nombre nuevo está libre, también renombra ese perfil. |
| `void eliminarProyecto(const std::string & nombre)` | Elimina la asignación de perfil del proyecto indicado. |
| `bool operator ==(const GestorPerfilesAtajosEditor & o) const` | Devuelve `true` si ambos gestores tienen perfiles globales, perfiles personalizados y asignaciones iguales. |
| `bool operator !=(const GestorPerfilesAtajosEditor & o) const` | Devuelve la negación de `operator==` entre dos gestores de perfiles. |

## [`Configuracion/CamaraEdicion.h`](../../FunshiEngineGL/src/Configuracion/CamaraEdicion.h)

### `struct CamaraEdicion`

Estado persistido de la cámara libre del viewport del editor para una escena: si está configurada, posición, rotación como cuaternión, campo de visión, tamaño ortográfico y tipo de proyección (0 perspectiva, 1 ortográfica). Se guarda en la configuración del proyecto.

| Función | Descripción |
|---|---|
| `bool operator ==(const CamaraEdicion & o) const` | Devuelve `true` si ambas cámaras tienen igual indicador de configuración, posición, rotación, campo de visión, tamaño ortográfico y proyección. |
| `bool operator !=(const CamaraEdicion & o) const` | Devuelve la negación de `operator==` entre dos `CamaraEdicion`. |

### `struct EstadoEscenaEditor`

Estado del editor asociado a una escena: identificador de la cámara activa (-1 si ninguna) y la cámara libre de edición. `ConfigPersistence::Proyecto` guarda uno por escena.

| Función | Descripción |
|---|---|
| `bool operator ==(const EstadoEscenaEditor & o) const` | Devuelve `true` si ambos estados tienen la misma cámara activa y la misma cámara de edición. |
| `bool operator !=(const EstadoEscenaEditor & o) const` | Devuelve la negación de `operator==` entre dos `EstadoEscenaEditor`. |

## [`Configuracion/ConfigPersistence.h`](../../FunshiEngineGL/src/Configuracion/ConfigPersistence.h)

### `class ConfigPersistence`

Serialización de la configuración del editor en JSON. Define las estructuras `General` (configuración global) y `Proyecto` (configuración por proyecto) y ofrece funciones estáticas para leerlas y escribirlas en disco, además de convertir `Apariencia` a JSON y viceversa.

| Función | Descripción |
|---|---|
| `static void escribirJson(const std::string & ruta,const nlohmann::json & j)` | Escribe el JSON en `ruta` de forma atómica creando los directorios padre; delega en la función interna `escribirJson`. |
| `static nlohmann::json leerJson(const std::string & ruta)` | Lee el JSON de `ruta`; devuelve un objeto vacío si el archivo falta o no es válido. |
| `static General cargarGeneral(const std::string & ruta="")` | Carga la configuración general desde `ruta` o desde la ruta canónica si está vacía, tolerando archivo ausente o inválido con valores por defecto. Lee idioma normalizado, sensibilidades, volumen, escala, apariencia, mapas de atajos 3D y 2D, perfiles personalizados, asignaciones por proyecto y mods; si no hay `ultimoProyecto` también lee la sección `menu`. |
| `static void guardarGeneral(const General & g,const std::string & ruta="")` | Serializa la configuración general a JSON (idioma, sensibilidades, volumen, escala, apariencia, mapas de atajos 3D y 2D, perfiles personalizados, asignaciones por proyecto y mods) y la escribe de forma atómica en `ruta` o en la ruta canónica. Como mapa 3D usa `atajosEditor` cuando el global 3D tiene los valores por defecto y `atajosEditor` no. |
| `static Proyecto cargarProyecto(const std::string & nombreProyecto,const std::string & ruta="")` | Carga la configuración del proyecto desde `ruta` o desde su ruta canónica; si está vacía y no hay ruta explícita, prueba `Memory/Configuracion.json`. Lee la sección `editor` (gizmo, cámaras, escenas, dimensión, ventanas) y los mods, con valores por defecto para lo que falte. |
| `static void guardarProyecto(const Proyecto & p,const std::string & nombreProyecto,const std::string & ruta="")` | Guarda la configuración del proyecto sobre el JSON existente en disco, conservando las claves desconocidas; equivale a `guardarProyectoFusionado` sin estado base. |
| `static Proyecto guardarProyectoFusionado(const Proyecto & actual,const Proyecto * base,const std::string & nombreProyecto,const std::string & ruta="")` | Escribe la configuración del proyecto preservando las claves desconocidas del archivo. Si existe en disco y se pasa `base`, cada campo toma el valor local cuando difiere de `base` y el de disco en caso contrario, y los mapas de escenas, ventanas y mods se fusionan por clave. Devuelve la configuración resultante que quedó escrita. |
| `static nlohmann::json aparienciaToJson(const Apariencia & a)` | Convierte una `Apariencia` a JSON con tema, blanco y negro, acento, colores superior e inferior del cielo, clave del preset de skybox, radio de difuminado, color de colliders y, si hay alguno, el objeto `colores` con los colores personalizados. |
| `static Apariencia jsonToApariencia(const nlohmann::json & j)` | Construye una `Apariencia` desde JSON validando cada campo: si faltan `fondoSuperior` o `fondoInferior` usa la clave `fondo`, acota los colores del cielo y del collider a [0, 1], acepta el preset como clave o entero, limita `radioDifuminado` al rango admitido y lee los colores personalizados. |
| `static nlohmann::json coloresToJson(const Apariencia & a)` | Devuelve un objeto JSON con solo los colores personalizados de la apariencia (roles, estados, resaltado y marcadores), indexados por su clave. |
| `static void jsonAColores(const nlohmann::json & j,Apariencia & a)` | Lee del objeto JSON `colores` los colores personalizados de roles, estados, resaltado y marcadores y los fija en `a`; ignora entradas inválidas. |

### `struct ConfigPersistence::General`

Configuración global del editor guardada en `Configuraciones/Configuracion.json`: último proyecto abierto, idioma, sensibilidades de cámara, volumen maestro, escala de interfaz, perfil de apariencia, atajos y perfiles de atajos, y mods del motor habilitados.

### `struct ConfigPersistence::Proyecto`

Configuración de un proyecto guardada en `Memory/ConfiguracionProyecto.json`: ventana de cámaras, operación y espacio del gizmo, cámara activa y cámara de edición de la escena abierta, estado por escena, dimensión 2D/3D, paneles abiertos y mods habilitados del proyecto.

## [`Configuracion/ConfigPersistence.cpp`](../../FunshiEngineGL/src/Configuracion/ConfigPersistence.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `int pidActualConfig()` | Devuelve el identificador del proceso actual (`_getpid` en Windows, `getpid` en el resto), usado para nombrar archivos temporales. |
| `void escribirJson(const std::string & ruta,const nlohmann::json & j)` | Escribe el JSON con sangría de 2 espacios de forma atómica: crea los directorios padre, escribe a un temporal único por proceso y secuencia y lo renombra sobre `ruta`. Si el renombrado falla, borra el temporal y escribe directamente sobre el destino; si no puede abrir el temporal no escribe nada. |
| `nlohmann::json leerJson(const std::string & ruta)` | Lee y parsea el JSON de `ruta`. Devuelve un objeto vacío si el archivo no existe, si el contenido no es un objeto o si el parseo falla, en cuyo caso registra una advertencia de diagnóstico. |
| `void leerCamaraEdicion(const nlohmann::json & ce,CamaraEdicion & out)` | Rellena `out` desde el objeto JSON `camaraEdicion`, aceptando solo valores numéricos finitos: posición de 3 componentes, rotación de 4, campo de visión entre 1 y 179, tamaño ortográfico mayor que 0.01 y proyección 0 o 1. Marca la cámara como configurada solo si la posición es válida. |
| `nlohmann::json camaraEdicionAJson(const CamaraEdicion & c)` | Convierte una `CamaraEdicion` a un objeto JSON con `posicion`, `rotacion`, `fov`, `orthoSize` y `proyeccion`. |
| `nlohmann::json colorAJson(const ColorOpcional & c)` | Convierte un `ColorOpcional` en una lista JSON RGBA de cuatro números. |
| `bool jsonAColor(const nlohmann::json & j,ColorOpcional & out)` | Lee un color JSON `[r,g,b]` o `[r,g,b,a]`, acota cada canal a [0, 1] y lo fija como personalizado en `out`. Devuelve `false` si no es una lista de 3 o 4 números finitos. |

## [`Configuracion/ConfigRendimiento.h`](../../FunshiEngineGL/src/Configuracion/ConfigRendimiento.h)

### `struct ConfigRendimiento`

Interruptores de rendimiento de un proyecto, persistidos en `Memory/Rendimiento.json`: perfil, opciones de dibujado, calidad, sombras y física. No depende de OpenGL ni de GLFW, por lo que lo usan el editor, el juego exportado y la CLI; conserva las claves desconocidas del archivo al guardar y `actual()` expone la instancia global.

| Función | Descripción |
|---|---|
| `static const char * nombre(Perfil p)` | Devuelve el nombre en minúsculas de un perfil (`"bajo"`, `"medio"`, `"alto"` o `"personalizado"`). |
| `static bool perfilDesdeNombre(const std::string & n,Perfil & p)` | Convierte el nombre `n` en un `Perfil` y lo escribe en `p`. Devuelve `false` si el nombre no se reconoce. |
| `static const char * nombre(AnimacionFueraDeCamara a)` | Devuelve el nombre en minúsculas del modo de animación fuera de cámara (`"normal"`, `"reducir"` o `"pausar"`). |
| `static bool animacionDesdeNombre(const std::string & n,AnimacionFueraDeCamara & a)` | Convierte el nombre `n` en un modo `AnimacionFueraDeCamara` y lo escribe en `a`. Devuelve `false` si el nombre no se reconoce. |
| `void aplicarPerfil(Perfil p)` | Aplica un perfil predefinido: ajusta tamaño mínimo en píxeles, sesgo de LOD, partículas por distancia, animación fuera de cámara, distancia y resolución de sombras, y activa descarte por frustum y distancia, instanciado, lotes estáticos, LOD y caché de sombras. Con `Personalizado` solo cambia el perfil; nunca modifica la física. |
| `int validar()` | Acota todos los valores a sus rangos válidos: distancias, tamaños, sesgo de LOD, resolución del impostor (potencia de dos entre 64 y 512), vistas del impostor (1, 4, 8 o 16), resolución de sombras (potencia de dos entre 256 y 8192), Hz y subpasos de física, cantidad de capas y pares `noChocan` ordenados, en rango y sin repetir. Devuelve la cantidad de valores corregidos. |
| `nlohmann::json aJson() const` | Serializa la configuración a JSON sobre una copia de `original`, de modo que se conservan las claves desconocidas, escribiendo versión, perfil y los grupos `dibujado`, `calidad`, `sombras` y `fisica`. |
| `static ConfigRendimiento desdeJson(const nlohmann::json & j,std::string * error=nullptr)` | Construye una configuración desde JSON leyendo cada clave conocida con su tipo; los valores de tipo incorrecto se ignoran y el primer problema se escribe en `error` si no es nulo. Guarda el JSON en `original` y termina llamando a `validar()`. |
| `static bool cargar(const std::string & ruta,ConfigRendimiento & salida,std::string * error=nullptr)` | Carga la configuración desde `ruta` en `salida`. Si el archivo no existe deja los valores por defecto y devuelve `true`; devuelve `false` con el motivo en `error` si no se puede abrir o el JSON es inválido. |
| `bool guardar(const std::string & ruta,std::string * error=nullptr) const` | Escribe la configuración en `ruta` creando los directorios padre, mediante un archivo `.tmp` que luego se renombra sobre el destino. Devuelve `false` con el motivo en `error` si la escritura o el reemplazo fallan. |
| `static ConfigRendimiento & actual()` | Devuelve la instancia global estática de la configuración de rendimiento que usa el motor en ejecución. |

### `enum ConfigRendimiento::Perfil`

Perfil de rendimiento predefinido: `Bajo`, `Medio`, `Alto` o `Personalizado` (los valores se ajustan a mano).

### `enum ConfigRendimiento::AnimacionFueraDeCamara`

Comportamiento de las animaciones de los objetos fuera de cámara: `Normal` (se actualizan siempre), `Reducir` (se actualizan con menos frecuencia) o `Pausar`.

### `struct ConfigRendimiento::Dibujado`

Opciones de dibujado: descarte por frustum, por distancia y por tamaño mínimo en píxeles, descarte de caras traseras, ordenamiento de objetos, instanciado, lotes estáticos, oclusión y división de mallas en clústeres con su mínimo de triángulos, margen de frustum y radio cercano siempre cargado.

### `struct ConfigRendimiento::Calidad`

Opciones de calidad: niveles de detalle (LOD) con su sesgo y generación automática, impostores para mallas lejanas con su umbral, resolución por vista y cantidad de vistas, reducción de partículas por distancia y comportamiento de animaciones fuera de cámara.

### `struct ConfigRendimiento::Sombras`

Opciones de sombras: distancia máxima (0 usa la de cada luz), reutilización de mapas de sombra estáticos y resolución máxima del mapa.

### `struct ConfigRendimiento::Fisica`

Opciones de física: frecuencia de simulación en Hz, subpasos máximos, interpolación, reposo de cuerpos, piso invisible en y = -1, casco simplificado para `MallaCollider` grandes, nombres de capas de colisión (hasta 32) y pares de capas que no chocan entre sí.

| Función | Descripción |
|---|---|
| `std::uint32_t mascaraCapa(int capa) const` | Devuelve la máscara de 32 bits de capas con las que choca `capa`: parte de todas activas y apaga el bit de cada capa que forma un par en `noChocan` con ella. |
| `bool chocan(int a,int b) const` | Devuelve `true` si las capas `a` y `b` chocan entre sí según `noChocan`. |
| `void fijarChocan(int a,int b,bool si)` | Define si las capas `a` y `b` chocan: quita el par de `noChocan` y, si `si` es falso, lo vuelve a agregar ordenado. |

## [`Configuracion/DimensionProyecto.h`](../../FunshiEngineGL/src/Configuracion/DimensionProyecto.h)

### `enum DimensionProyecto`

Dimensión de un proyecto, elegida al crearlo: `DosD` (valor 2, plano XY con cámara ortográfica) o `TresD` (valor 3, mundo con profundidad). El valor entero es el que se persiste en JSON.

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline int dimensionProyectoAEntero(DimensionProyecto d)` | Devuelve el entero persistido de la dimensión (2 o 3). |
| `inline DimensionProyecto dimensionProyectoDesdeEntero(int valor)` | Convierte el entero persistido en `DimensionProyecto`: 2 da `DosD` y cualquier otro valor `TresD`. |

## [`Configuracion/EditorConfig.h`](../../FunshiEngineGL/src/Configuracion/EditorConfig.h)

### `class EditorConfig`

Configuración del editor en memoria. Agrupa en `Datos` la configuración general y la del proyecto activo, las carga y guarda a través de `ConfigPersistence`, expone como funciones estáticas las rutas de `ProjectPaths` y la gestión de proyectos de `ProjectManager`, y convierte rutas de assets entre absolutas y relativas a la carpeta `src` del proyecto.

| Función | Descripción |
|---|---|
| `static std::string directorioBaseDatos()` | Devuelve el directorio raíz `FunshiEngine-DATA`; delega en `ProjectPaths::directorioBase`. |
| `static std::string directorioProyecto(const std::string & nombreProyecto="Nuevo Proyecto")` | Devuelve el directorio raíz del proyecto, resuelto desde el registro de proyectos o bajo `Proyects/`; delega en `ProjectPaths::directorioProyecto`. |
| `static std::string directorioMemory(const std::string & nombreProyecto="Nuevo Proyecto")` | Devuelve el directorio `Memory` del proyecto; delega en `ProjectPaths::directorioMemory`. |
| `static std::string directorioSrc(const std::string & nombreProyecto="Nuevo Proyecto")` | Devuelve el directorio `src<Proyecto>` del proyecto, raíz del explorador de archivos; delega en `ProjectPaths::directorioSrc`. |
| `static std::string nombreRaizSrc(const std::string & nombreProyecto="Nuevo Proyecto")` | Devuelve el nombre de la carpeta `src<Proyecto>`; delega en `ProjectPaths::nombreRaizSrc`. |
| `static std::string rutaConfiguracionGeneral()` | Devuelve la ruta de `Configuraciones/Configuracion.json`; delega en `ProjectPaths::rutaConfiguracionGeneral`. |
| `static std::string rutaConfiguracionProyecto(const std::string & nombreProyecto="Nuevo Proyecto")` | Devuelve la ruta de `Memory/ConfiguracionProyecto.json` del proyecto; delega en `ProjectPaths::rutaConfiguracionProyecto`. |
| `static std::string directorioBinarios(const std::string & nombreProyecto="Nuevo Proyecto")` | Devuelve el directorio `Memory/Binarios` del proyecto; delega en `ProjectPaths::directorioBinarios`. |
| `static std::string rutaScenePrefijo(const std::string & nombreProyecto="Nuevo Proyecto")` | Devuelve el prefijo `Memory/Binarios/Scene` de los archivos binarios de escena; delega en `ProjectPaths::rutaScenePrefijo`. |
| `static std::string rutaSceneBBDD(const std::string & nombreProyecto="Nuevo Proyecto")` | Devuelve la ruta de `Memory/Binarios/SceneBBDDObjetos.txt`; delega en `ProjectPaths::rutaSceneBBDD`. |
| `static std::string rutaSceneDir(const std::string & nombreProyecto="Nuevo Proyecto")` | Devuelve el directorio `Memory/Binarios/Scene/` del proyecto; delega en `ProjectPaths::rutaSceneDir`. |
| `static std::string rutaImguiIni(const std::string & nombreProyecto="Nuevo Proyecto")` | Devuelve la ruta del `imgui.ini` del proyecto dentro de `Memory`; delega en `ProjectPaths::rutaImguiIni`. |
| `static std::string directorioScripts(const std::string & nombreProyecto="Nuevo Proyecto")` | Devuelve el directorio `Scripts` dentro de `src<Proyecto>`; delega en `ProjectPaths::directorioScripts`. |
| `static std::string directorioExportaciones()` | Devuelve el directorio `Exportaciones` de `FunshiEngine-DATA`; delega en `ProjectPaths::directorioExportaciones`. |
| `static std::string directorioExportacion(const std::string & nombreExportacion)` | Devuelve el directorio de una exportación concreta dentro de `Exportaciones`; delega en `ProjectPaths::directorioExportacion`. |
| `static std::string directorioProyects()` | Devuelve el directorio `Proyects` de `FunshiEngine-DATA`; delega en `ProjectPaths::directorioProyects`. |
| `static std::string directorioConfiguraciones()` | Devuelve el directorio `Configuraciones` de `FunshiEngine-DATA`; delega en `ProjectPaths::directorioConfiguraciones`. |
| `static void asegurarEstructuraProyecto(const std::string & nombreProyecto="Nuevo Proyecto")` | Crea la estructura base de datos y la del proyecto indicado (`"Nuevo Proyecto"` si el nombre está vacío) mediante `ProjectManager`. |
| `static void asegurarEstructuraBase()` | Crea la estructura base de `FunshiEngine-DATA` sin crear ningún proyecto; delega en `ProjectManager::asegurarEstructuraBase`. |
| `static bool renombrarProyecto(const std::string & viejo,const std::string & nuevo)` | Renombra un proyecto en disco; delega en `ProjectManager::renombrarProyecto` y devuelve su resultado. |
| `static bool eliminarProyecto(const std::string & nombre)` | Elimina un proyecto; delega en `ProjectManager::eliminarProyecto` y devuelve su resultado. |
| `static void fijarRaizAssets(const std::string & srcRoot)` | Fija la raíz de assets usada para relativizar y absolutizar rutas guardadas. |
| `static void limpiarRaizAssets()` | Vacía la raíz de assets, con lo que las rutas dejan de convertirse. |
| `static bool hayRaizAssets()` | Devuelve `true` si hay una raíz de assets fijada. |
| `static const std::string & raizAssetsFijada()` | Devuelve la raíz de assets fijada (vacía si no hay ninguna). |
| `static std::string relativizarRuta(const std::string & rutaAbsoluta)` | Convierte una ruta absoluta en relativa a la raíz de assets si cae bajo ella (cadena vacía si coincide con la raíz); en otro caso, o sin raíz fijada, la devuelve sin cambios. |
| `static std::string absolutizarRuta(const std::string & rutaGuardada)` | Convierte una ruta guardada relativa en absoluta anteponiendo la raíz de assets; devuelve la ruta sin cambios si está vacía, ya es absoluta o no hay raíz fijada. |
| `static std::string reemplazarPrefijoRuta(const std::string & ruta,const std::string & anterior,const std::string & reemplazo)` | Si `ruta` cae bajo el prefijo `anterior`, devuelve la ruta con ese prefijo sustituido por `reemplazo`; devuelve una cadena vacía si no cae bajo él, si `anterior` está vacío o si ambos prefijos son iguales. |
| `static std::string rutaPorDefecto()` | Devuelve la ruta de la configuración general, que es la que se carga al arrancar sin argumentos. |
| `static std::string directorioProyectoPorDefecto()` | Devuelve el directorio `Memory` del proyecto `"Nuevo Proyecto"`. |
| `void cargar(const std::string & ruta)` | Carga la configuración general desde `ruta` (o la canónica) y después la configuración del proyecto que quedó como activo. |
| `void guardar(const std::string & ruta)` | Guarda la configuración general en `ruta` y la del proyecto activo en su ruta canónica. |
| `void guardarGeneral(const std::string & ruta="")` | Vuelca los campos generales de `Datos` a `ConfigPersistence::General` y los escribe en disco de inmediato; si el perfil global 3D tiene valores por defecto y `atajosEditor` no, copia este al perfil. Marca el guardado diferido como hecho y registra el instante de escritura. |
| `void cargarGeneral(const std::string & ruta="")` | Carga la configuración general y copia sus campos a `Datos` sin tocar los del proyecto; el proyecto activo solo se reemplaza si el archivo tiene `ultimoProyecto`. |
| `void guardarProyecto(const std::string & nombreProyecto,const std::string & ruta="")` | Guarda la configuración del proyecto fusionando con el disco: incluye la escena abierta en el mapa de escenas, usa como base el último estado leído o escrito de esa misma ruta para preservar cambios externos, adopta en `Datos` el resultado fusionado y lo registra como nueva base. |
| `void cargarProyecto(const std::string & nombreProyecto,const std::string & ruta="")` | Carga la configuración del proyecto y reemplaza los campos de proyecto de `Datos` (sin fusionar con el proyecto anterior). Registra lo leído y la ruta como base para fusiones posteriores. |
| `bool recargarProyectoExterno(const std::string & nombreProyecto,const std::string & ruta="")` | Relee la configuración del proyecto desde disco y adopta solo los valores cambiados externamente que no se modificaron en el editor, fusionando por clave escenas, ventanas y mods. Si no hay base para esa ruta hace una carga completa. Actualiza la base y devuelve `true` si cambió algún dato. |
| `void solicitarGuardadoGeneral(const std::string & ruta="")` | Marca la configuración general para guardarse en `ruta` e intenta volcarla de inmediato. |
| `void volcarGuardadoGeneral()` | Escribe la configuración general marcada para guardar si pasaron al menos 250 ms desde la última escritura; si no hay nada marcado o no pasó el intervalo, no hace nada. |
| `const Datos & datos() const` | Devuelve una referencia constante a los datos de configuración. |
| `Datos & datos()` | Devuelve una referencia modificable a los datos de configuración. |
| `const MapaAtajosEditor & resolverAtajosActivos() const` | Devuelve el mapa de atajos activo para el proyecto actual según su perfil asignado y su dimensión 2D o 3D. |
| `void restablecer()` | Restablece los datos a sus valores por defecto y descarta la base de disco del proyecto. |

### `struct EditorConfig::Datos`

Datos de configuración del editor: proyecto activo, idioma, sensibilidades de cámara, volumen maestro y escala de interfaz (parte general), estado del gizmo, cámara activa y de edición, escena abierta y estado por escena, dimensión del proyecto y paneles abiertos (parte de proyecto), mods del motor y del proyecto, apariencia y atajos.

### `struct EditorConfig::BaseProyectoDisco`

Copia de los campos de proyecto tal como se leyeron o escribieron por última vez en disco, junto con su ruta; sirve de base para detectar qué cambió en el editor y qué cambió externamente al guardar o recargar.

## [`Configuracion/EditorConfig.cpp`](../../FunshiEngineGL/src/Configuracion/EditorConfig.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::string & raizAssets()` | Devuelve una referencia a la cadena estática que guarda la raíz de assets del proyecto activo (carpeta `src<Proyecto>`), vacía si no hay ninguna fijada. |
| `bool esRutaAbsoluta(const std::string & ruta)` | Devuelve `true` si la ruta empieza con `/` o `\` o con una letra de unidad seguida de `:`. |

## [`Configuracion/ProjectManager.h`](../../FunshiEngineGL/src/Configuracion/ProjectManager.h)

### `class ProjectManager`

Gestión de proyectos en disco: crea la estructura base de `FunshiEngine-DATA`, descubre, busca, crea, renombra, elimina y desvincula proyectos, manteniendo sincronizado el registro `proyectos.json` y el archivo `.fnep` de cada proyecto. Todas sus funciones son estáticas.

| Función | Descripción |
|---|---|
| `static void asegurarEstructuraBase()` | Crea las carpetas `Proyects`, `Configuraciones`, `Exportaciones` y `Mods`, mueve a `Proyects` las carpetas de proyecto ubicadas en la raíz de datos, copia `Configuracion.json` de la raíz a `Configuraciones` si falta allí, sincroniza `proyectos.json` con `Proyects` y genera el `.fnep` de los proyectos válidos que no lo tengan. Se puede llamar repetidamente. |
| `static std::vector<Proyecto> descubrirProyectos()` | Devuelve la lista ordenada por nombre de proyectos existentes en disco, tomados primero de `proyectos.json` y luego de las carpetas de `Proyects`, sin duplicados por nombre y descartando nombres inválidos o que empiezan con punto. |
| `static std::optional<Proyecto> buscarProyecto(const std::string & nombre)` | Busca un proyecto por nombre resolviendo su carpeta desde el registro o `Proyects`; devuelve `std::nullopt` si el nombre es inválido o la carpeta no existe. |
| `static bool crearProyecto(const std::string & nombre,const std::string & ubicacionPadre=std::string ())` | Crea o completa la estructura de un proyecto (`Memory/Binarios/Scene` y `src<nombre>`) en `ubicacionPadre` o en `Proyects`, lo registra en `proyectos.json` y asegura su `.fnep`. Devuelve `false` si el nombre es inválido o falla la escritura. |
| `static bool crearProyectoNuevo(const std::string & nombre,std::error_code & error,const std::string & ubicacionPadre=std::string ())` | Crea un proyecto nuevo reservando su carpeta de forma exclusiva (falla si ya existe), crea `Memory/Binarios/Scene` y `src<nombre>`, lo registra, genera el `.fnep` y escribe un `Rendimiento.json` por defecto. Si algo falla revierte las carpetas creadas y deja el motivo en `error` (`invalid_argument`, `file_exists` o `io_error`). |
| `static bool renombrarProyecto(const std::string & viejo,const std::string & nuevo)` | Renombra la carpeta del proyecto dentro de su misma carpeta padre, junto con su subcarpeta `src<viejo>`, actualiza `proyectos.json` y reemplaza el `.fnep` por uno con el nombre nuevo. Devuelve `false` si algún nombre es inválido, el origen no existe, el destino ya existe o falla una operación de disco. |
| `static bool eliminarProyecto(const std::string & nombre)` | Elimina recursivamente la carpeta del proyecto y lo quita de `proyectos.json`; la operación no se puede deshacer. Devuelve `false` si el nombre es inválido, la carpeta no existe o el borrado falla. |
| `static bool desvincularProyecto(const std::string & nombre)` | Quita el proyecto de `proyectos.json` sin borrar su carpeta. Devuelve `false` si el nombre es inválido o la escritura del registro falla. |
| `static void migrarProyectosAntiguosEn(const std::string & base,const std::string & destino)` | Mueve a `destino` cada subcarpeta de `base` cuyo nombre sea un nombre de proyecto válido y que no exista ya en `destino`; crea `destino` si falta. |
| `static void migrarProyectosAntiguos()` | Mueve a `Proyects` las carpetas de proyecto que estén directamente en la raíz de datos. |
| `static void migrarConfiguracionGlobal()` | Copia `Configuracion.json` de la raíz de datos a `Configuraciones` si existe allí y aún no existe en el destino. |
| `static bool crearEstructuraProyecto(const std::string & nombre)` | Crea las carpetas `Memory/Binarios/Scene` y `src<nombre>` del proyecto; si el proyecto no tiene `SceneBBDDObjetos.txt` y existe uno en `Binarios` de la raíz de datos, lo copia junto con su carpeta `Scene`. Devuelve `false` si no puede crear alguna carpeta. |

### `struct ProjectManager::Proyecto`

Descripción de un proyecto descubierto: nombre, ruta de su carpeta, ruta de su carpeta `src<nombre>` y si es válido (existen `Memory` y `src<nombre>`).

## [`Configuracion/ProjectManager.cpp`](../../FunshiEngineGL/src/Configuracion/ProjectManager.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::error_code makeEc()` | Devuelve un `std::error_code` vacío. |
| `bool crearDirs(const std::string & path,std::error_code & ec)` | Crea `path` y sus directorios padre; devuelve `true` si no hubo error y deja el error en `ec`. |
| `bool existeDir(const std::string & path)` | Devuelve `true` si `path` existe y es un directorio, sin lanzar excepciones. |

## [`Configuracion/ProjectPaths.h`](../../FunshiEngineGL/src/Configuracion/ProjectPaths.h)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::string elegirRaizDeDatos(const std::string & rutaOriginal,const std::string & rutaUsuario)` | Devuelve `rutaOriginal` si es escribible, si no `rutaUsuario` cuando no está vacía y es escribible; si ninguna lo es, devuelve `rutaOriginal`. |
| `std::string directorioEjecutable()` | Devuelve el directorio del ejecutable con separador final, o una cadena vacía si no se puede obtener. |
| `std::string rutaEjecutable()` | Devuelve la ruta completa del ejecutable del proceso (`GetModuleFileNameA` en Windows, `/proc/self/exe` en Linux), o una cadena vacía si no se puede obtener. |
| `std::string directorioDatosPorUsuario()` | Devuelve la carpeta de datos por usuario `FunshiEngineGL`, o una cadena vacía si el proceso no tiene variables de entorno de usuario. |
| `void fijarNombreJuegoActual(const std::string & nombreJuego)` | Fija el nombre del juego activo, usado por `directorioGuardadoJuego` cuando no se pasa un nombre. |
| `std::string directorioGuardadoJuego(const std::string & nombreJuego="")` | Devuelve la carpeta de partidas guardadas del juego: `FUNSHI_SAVE_DIR` si está definida, o `<base>/Saves/<nombre saneado>`, donde la base es `FUNSHI_HOME`, `FUNSHI_DATA_DIR`, `FUNSHI_PROJECTS_DATA_DIR`, la carpeta `home` de una instalación de Funshi Hub, la carpeta por usuario o la raíz de datos, en ese orden. |
| `std::string directorioFunshiHome()` | Devuelve la raíz compartida `FUNSHI_HOME` del ecosistema FunshiEngine resuelta según el entorno y la plataforma. |
| `std::string directorioBase()` | Devuelve la raíz `FunshiEngine-DATA` donde viven proyectos, escenas y configuración, resuelta una vez por proceso. |
| `std::string directorioBaseOriginal()` | Devuelve la ruta `FunshiEngine-DATA` junto al ejecutable, sea o no la raíz elegida. |
| `bool datosEnRutaDeUsuario()` | Devuelve `true` si la raíz de datos resuelta es distinta de la ubicación junto al ejecutable. |
| `bool migrarDatosDesdeRutaOriginal(std::string & mensaje)` | Si la raíz de datos no es la ubicación junto al ejecutable, copia a ella los datos de esa ubicación o, si está vacía, de la carpeta `FunshiEngine-DATA` por usuario, solo cuando el destino está vacío. Devuelve `true` y un texto para el usuario en `mensaje` si copió algo; devuelve `false` con `mensaje` vacío si no había nada que copiar, o con el error si la copia falló. |
| `bool copiarArbolSiDestinoVacio(const std::string & origen,const std::string & destino,std::string & error)` | Copia recursivamente `origen` dentro de `destino` conservando enlaces simbólicos, solo si `destino` no existe o está vacío. Devuelve `false` con `error` vacío si el destino ya tenía contenido, y `false` con el motivo si el origen no es un directorio o la copia falla. |
| `std::string directorioProyects()` | Devuelve la carpeta `Proyects` dentro de la raíz de datos. |
| `std::string directorioConfiguraciones()` | Devuelve la carpeta `Configuraciones` dentro de la raíz de datos. |
| `std::string directorioExportaciones()` | Devuelve la carpeta `Exportaciones` dentro de la raíz de datos. |
| `std::string directorioToolchains()` | Devuelve la carpeta `Toolchains` dentro de la raíz de datos, donde se guardan las herramientas de compilación descargadas. |
| `std::string rutaRegistroProyectos()` | Devuelve la ruta del registro de proyectos `proyectos.json` dentro de `Proyects`. |
| `std::string directorioProyectoEn(const std::string & ubicacionPadre,const std::string & nombreProyecto)` | Devuelve la carpeta `<ubicacionPadre>/<nombre>` de un proyecto, o `Proyects/<nombre>` si la ubicación está vacía o no se puede normalizar; usa `"Nuevo Proyecto"` si el nombre está vacío. |
| `std::string directorioProyecto(const std::string & nombreProyecto)` | Devuelve la carpeta del proyecto registrada en `proyectos.json` o, si no está registrado, `Proyects/<nombre>`; usa `"Nuevo Proyecto"` si el nombre está vacío. |
| `std::string directorioMemory(const std::string & nombreProyecto)` | Devuelve la carpeta `Memory` del proyecto, que contiene su configuración, escenas e índices. |
| `std::string directorioBinarios(const std::string & nombreProyecto)` | Devuelve la carpeta `Memory/Binarios` del proyecto. |
| `std::string nombreRaizSrc(const std::string & nombreProyecto)` | Devuelve el nombre de la carpeta de assets del proyecto, `src<nombre>`, usando `"Nuevo Proyecto"` si el nombre está vacío. |
| `std::string directorioSrc(const std::string & nombreProyecto)` | Devuelve la carpeta de assets `src<nombre>` del proyecto, raíz del explorador de archivos. |
| `std::string directorioScripts(const std::string & nombreProyecto)` | Devuelve la carpeta `Scripts` dentro de la carpeta de assets del proyecto. |
| `std::string rutaConfiguracionGeneral()` | Devuelve la ruta de la configuración general `Configuraciones/Configuracion.json`. |
| `std::string rutaConfiguracionProyecto(const std::string & nombreProyecto)` | Devuelve la ruta de la configuración del proyecto `Memory/ConfiguracionProyecto.json`. |
| `std::string rutaScenePrefijo(const std::string & nombreProyecto)` | Devuelve el prefijo `Memory/Binarios/Scene` de los archivos binarios de escena del proyecto. |
| `std::string rutaSceneBBDD(const std::string & nombreProyecto)` | Devuelve la ruta de `Memory/Binarios/SceneBBDDObjetos.txt` del proyecto. |
| `std::string rutaSceneDir(const std::string & nombreProyecto)` | Devuelve la carpeta `Memory/Binarios/Scene/` del proyecto, con separador final. |
| `std::string rutaIndiceEscenas(const std::string & nombreProyecto)` | Devuelve la ruta del índice de escenas `Memory/Escenas.json` del proyecto. |
| `std::string rutaEscena(const std::string & nombreProyecto,const std::string & prefijoRelativo)` | Devuelve la ruta absoluta de una escena a partir de su prefijo relativo a la carpeta `Memory` del proyecto. |
| `std::string rutaImguiIni(const std::string & nombreProyecto)` | Devuelve la ruta del `imgui.ini` del proyecto dentro de `Memory`. |
| `std::string directorioExportacion(const std::string & nombreExportacion)` | Devuelve la carpeta de una exportación concreta dentro de `Exportaciones`. |
| `bool esNombreValido(const std::string & nombre)` | Devuelve `true` si el nombre no está vacío, no contiene `/ \ : * ? " < > \|` y no es un nombre reservado. |
| `std::string directorioMods()` | Devuelve la carpeta global de mods del motor, `Mods`, dentro de la raíz de datos. |
| `std::string directorioModsProyecto(const std::string & nombreProyecto)` | Devuelve la carpeta `Mods` del proyecto. |

## [`Configuracion/ProjectPaths.cpp`](../../FunshiEngineGL/src/Configuracion/ProjectPaths.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::string exeDir()` | Devuelve el directorio del ejecutable con separador final, obtenido con `GetModuleFileNameA` en Windows o `/proc/self/exe` en Linux; devuelve una cadena vacía si no se puede determinar. |
| `bool esReservado(const std::string & nombre)` | Devuelve `true` si el nombre coincide con una carpeta o archivo reservado de la raíz de datos (`Proyects`, `Configuraciones`, `Exportaciones`, `Binarios`, `Memory`, `Mods`, `cache`, `Toolchains`, `logs`, entre otros) o empieza con `src` seguido de más caracteres. |
| `std::string directorioDatosUsuario()` | Devuelve la carpeta de datos por usuario `FunshiEngineGL`: bajo `%APPDATA%` en Windows, o bajo `$XDG_DATA_HOME` o `~/.local/share` en Linux; vacía si no hay variables de entorno de usuario. |
| `std::string funshiHomeResuelto()` | Resuelve la raíz `FUNSHI_HOME`: la variable de entorno si está definida (normalizada a absoluta), la carpeta `home` de una versión instalada por Funshi Hub si el ejecutable está en `<version>/motor` junto a `version.json`, o `FunshiEngine` bajo `%LOCALAPPDATA%`/`%APPDATA%` en Windows o `$XDG_DATA_HOME`/`~/.local/share` en Linux. |
| `bool modoPortableActivado()` | Devuelve `true` si existe el archivo marcador `.funshi-portable` junto al ejecutable. |
| `bool esEscribible(const std::string & dir)` | Comprueba si se puede escribir en `dir`: crea el directorio si falta, crea y borra un archivo de prueba. Devuelve `false` si alguno de los pasos falla. |
| `std::string baseOriginal()` | Devuelve la ruta `FunshiEngine-DATA` junto al ejecutable, o relativa al directorio de trabajo si no se conoce el directorio del ejecutable. |
| `std::string normalizarRutaAbsoluta(const std::string & ruta)` | Convierte la ruta en absoluta y normalizada léxicamente; si está vacía o la conversión falla, la devuelve sin cambios. |
| `std::string baseResuelta()` | Resuelve una sola vez por proceso la raíz `FunshiEngine-DATA` en este orden: `FUNSHI_DATA_DIR` o `FUNSHI_PROJECTS_DATA_DIR`, `FUNSHI_HOME/FunshiEngine-DATA` si la variable está definida, la carpeta junto al ejecutable en modo portable, la raíz del ecosistema si es escribible y, por último, la carpeta junto al ejecutable o la carpeta por usuario según cuál sea escribible. |
| `std::string & nombreJuegoGuardado()` | Devuelve una referencia a la cadena estática con el nombre del juego activo usado para la carpeta de guardado. |
| `std::string sanitizarNombreGuardado(const std::string & texto)` | Sanea un nombre para usarlo como carpeta de guardado: conserva letras, dígitos, `-` y `_`, convierte espacios y puntos en `_` y descarta el resto. Devuelve `"Juego"` si el resultado queda vacío. |

## [`Configuracion/Proyecto/ArchivoProyecto.h`](../../FunshiEngineGL/src/Configuracion/Proyecto/ArchivoProyecto.h)

### `struct ArchivoProyecto::Datos`

Contenido de un archivo de proyecto `.fnep`: nombre del proyecto, versión del formato y versión del motor que lo escribió.

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::string rutaDe(const std::string & nombreProyecto)` | Devuelve la ruta del archivo `.fnep` del proyecto: `<carpeta del proyecto>/<nombre>.fnep`. |
| `bool escribir(const std::string & ruta,const Datos & datos,std::string & error)` | Escribe un `.fnep` en `ruta` con `formato`, `version`, `nombre` y `motor` (la versión actual del motor si `datos.motor` está vacío), mediante un `.tmp` renombrado sobre el destino. Devuelve `false` con el motivo en `error` si la escritura o el reemplazo fallan. |
| `std::optional<Datos> leer(const std::string & ruta,std::string & error)` | Lee y valida un `.fnep`: debe existir, no superar el tamaño máximo, ser JSON con `formato` igual a `"fnep"`, una versión soportada y un nombre de proyecto válido. Devuelve los datos o `std::nullopt` con el motivo en `error`. |
| `bool asegurar(const std::string & nombreProyecto,std::string & error)` | Crea el `.fnep` del proyecto si todavía no existe. Devuelve `true` si ya existía o se escribió, y `false` con el motivo en `error` si no existe la carpeta del proyecto o falla la escritura. |
| `std::optional<std::string> resolverApertura(const std::string & rutaFnep,std::string & error)` | Valida un `.fnep` que se quiere abrir: lo lee, comprueba que su carpeta tenga `Memory` y `src<nombre>` y que no haya otro proyecto con el mismo nombre registrado en otra carpeta existente, y registra la ubicación en `proyectos.json`. Devuelve el nombre del proyecto o `std::nullopt` con el motivo en `error`. |

## [`Configuracion/Proyecto/ArchivoProyecto.cpp`](../../FunshiEngineGL/src/Configuracion/Proyecto/ArchivoProyecto.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool mismaRuta(const fs::path & a,const fs::path & b)` | Devuelve `true` si dos rutas apuntan al mismo lugar comparando sus formas canónicas (`weakly_canonical`); si no se pueden canonizar, compara sus formas normalizadas léxicamente. |

## [`Configuracion/Proyecto/ImportarProyecto.h`](../../FunshiEngineGL/src/Configuracion/Proyecto/ImportarProyecto.h)

### `enum ImportarProyecto::Problema`

Resultado de analizar o importar un proyecto: `Ninguno`, `NoExiste` (la ruta no existe), `NoEsProyecto` (faltan `Memory` y `src<Nombre>`), `YaEstaEnProyectos`, `NombreInvalido`, `NombreRepetido` o `ErrorCopia` (fallo de disco al copiar o renombrar).

### `struct ImportarProyecto::Origen`

Proyecto de origen analizado para importar o vincular: problema detectado, carpeta normalizada, nombre del proyecto (el de su carpeta `src<Nombre>`) y versión del motor indicada en su `.fnep`, si tiene.

| Función | Descripción |
|---|---|
| `bool valido() const` | Devuelve `true` si el análisis no encontró ningún problema. |

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `Origen analizar(const std::string & ruta,const std::string & raizProyectos)` | Analiza una carpeta de proyecto o su `.fnep`: verifica que exista, toma el nombre de la carpeta o del `.fnep` según cuál tenga `src<Nombre>` y `Memory`, y marca `YaEstaEnProyectos` si está dentro de `raizProyectos`. Devuelve el `Origen` con el problema encontrado. |
| `Origen analizar(const std::string & ruta)` | Analiza la carpeta o `.fnep` indicados usando como raíz de proyectos la carpeta `Proyects` de la raíz de datos. |
| `Origen analizarParaRegistro(const std::string & ruta,const std::string & rutaRegistro=std::string ())` | Analiza la carpeta sin comprobar la raíz de proyectos y marca `YaEstaEnProyectos` si esa carpeta ya está registrada en el registro `rutaRegistro`. |
| `Problema validarNombre(const std::string & nombre,const std::string & raizProyectos)` | Valida el nombre de destino de una importación: `NombreInvalido` si no es válido o empieza con punto, `NombreRepetido` si ya existe una entrada con ese nombre en `raizProyectos`, y `Ninguno` en otro caso. |
| `Problema importar(const Origen & origen,const std::string & nombreDestino,const std::string & raizProyectos)` | Importa una copia del proyecto en `raizProyectos`: copia la carpeta a una carpeta temporal oculta (los enlaces se copian como enlaces), renombra `src<Origen>` si cambia el nombre, deja un único `.fnep` con el nombre de destino y solo al final la renombra al destino. Ante cualquier fallo borra el temporal y devuelve el problema. |
| `Problema importar(const Origen & origen,const std::string & nombreDestino)` | Importa una copia del proyecto con el nombre indicado en `Proyects` y la registra en `proyectos.json`; delega en `importarEn`. |
| `Problema importarEn(const Origen & origen,const std::string & nombreDestino,const std::string & ubicacionDestino,const std::string & rutaRegistro=std::string ())` | Importa una copia del proyecto en `ubicacionDestino` (o en `Proyects` si está vacía) y la registra en el registro `rutaRegistro`. Devuelve `NombreRepetido` si ya hay un proyecto registrado con ese nombre en una carpeta existente, o el problema de la copia o del registro. |
| `Problema vincular(const Origen & origen,const std::string & nombreDestino,const std::string & rutaRegistro=std::string ())` | Registra el proyecto en su ubicación actual sin copiarlo; si el nombre de destino difiere, renombra en el lugar `src<Nombre>` y reemplaza el `.fnep`. Devuelve `YaEstaEnProyectos` si la carpeta ya está registrada, `NombreRepetido` si el nombre está ocupado, o `ErrorCopia` si falla una operación de disco. |

## [`Configuracion/Proyecto/ImportarProyecto.cpp`](../../FunshiEngineGL/src/Configuracion/Proyecto/ImportarProyecto.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool esDirectorio(const fs::path & p)` | Devuelve `true` si la ruta es un directorio existente, sin lanzar excepciones. |
| `bool tieneEstructura(const fs::path & carpeta,const std::string & nombre)` | Devuelve `true` si el nombre no está vacío y la carpeta contiene las subcarpetas `Memory` y `src<nombre>`. |
| `fs::path normalizada(const fs::path & p)` | Devuelve la ruta canónica (`weakly_canonical`) o, si falla, la absoluta normalizada léxicamente. |
| `bool estaDentroDe(const fs::path & p,const fs::path & raiz)` | Devuelve `true` si la ruta `p`, normalizada, está dentro de `raiz` o coincide con ella, comparando componente a componente. |
| `bool leerFnep(const fs::path & carpeta,ArchivoProyecto::Datos & datos)` | Busca en la carpeta un `.fnep` legible, primero `<nombre de carpeta>.fnep` y luego cualquier otro con esa extensión, y deja su contenido en `datos`. Devuelve `false` si no encuentra ninguno válido. |
| `void borrarSinError(const fs::path & p)` | Borra recursivamente la ruta ignorando cualquier error. |

## [`Configuracion/Proyecto/RegistroProyectos.h`](../../FunshiEngineGL/src/Configuracion/Proyecto/RegistroProyectos.h)

### `struct RegistroProyectos::Entrada`

Entrada del registro de proyectos: nombre, ruta normalizada de su carpeta y marca de tiempo en milisegundos de la última apertura o creación (0 si nunca se abrió desde el editor).

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::string rutaPorDefecto()` | Devuelve la ruta por defecto del registro, `Proyects/proyectos.json`. |
| `std::string normalizarRuta(const std::string & ruta)` | Normaliza una ruta para compararla y guardarla: forma canónica o, si falla, absoluta normalizada léxicamente, sin separador final. Devuelve una cadena vacía si la entrada está vacía. |
| `bool mismosNombres(const std::string & a,const std::string & b)` | Compara dos nombres de proyecto: sin distinguir mayúsculas y minúsculas en Windows y de forma exacta en el resto. |
| `bool mismasRutas(const std::string & a,const std::string & b)` | Devuelve `true` si dos rutas normalizadas coinciden (sin distinguir mayúsculas en Windows); devuelve `false` si alguna queda vacía. |
| `std::vector<Entrada> leer(const std::string & rutaArchivo=std::string ())` | Devuelve las entradas del registro de proyectos, usando la caché cuando el archivo no cambió. |
| `bool guardar(const std::vector<Entrada> & entradas,std::string & error,const std::string & rutaArchivo=std::string ())` | Escribe el registro de forma atómica (temporal y renombrado), descartando entradas inválidas, normalizando rutas, eliminando duplicados por nombre y ordenando por nombre, y actualiza la caché bajo el mutex. Devuelve `false` con el motivo en `error` si no puede crear la carpeta, escribir o reemplazar el archivo. |
| `std::optional<std::string> buscarRuta(const std::string & nombre,const std::string & rutaArchivo=std::string ())` | Devuelve la ruta registrada del proyecto con ese nombre, o `std::nullopt` si el nombre está vacío o no está registrado. |
| `std::optional<Entrada> buscarPorRuta(const std::string & rutaCarpeta,const std::string & rutaArchivo=std::string ())` | Devuelve la entrada cuyo directorio coincide con `rutaCarpeta`, o `std::nullopt` si no hay ninguna. |
| `bool registrar(const std::string & nombre,const std::string & rutaCarpeta,std::string & error,const std::string & rutaArchivo=std::string ())` | Agrega o actualiza la entrada del proyecto con la ruta normalizada y guarda el registro; si ya estaba igual y el archivo existe, no escribe. Devuelve `false` con el motivo en `error` si el nombre o la ruta son inválidos o falla la escritura. |
| `bool eliminar(const std::string & nombre,std::string & error,const std::string & rutaArchivo=std::string ())` | Quita del registro la entrada con ese nombre y lo guarda. Devuelve `true` sin escribir si el nombre está vacío o no estaba registrado. |
| `bool renombrar(const std::string & viejo,const std::string & nuevo,const std::string & rutaNueva,std::string & error,const std::string & rutaArchivo=std::string ())` | Cambia el nombre y la ruta de la entrada `viejo` a `nuevo` y `rutaNueva` (o agrega la entrada si no existía) y guarda el registro. Devuelve `false` si los parámetros son inválidos o falla la escritura. |
| `bool sincronizarConCarpeta(const std::string & raizProyects,std::string & error,const std::string & rutaArchivo=std::string ())` | Agrega al registro las subcarpetas de `raizProyects` con nombre válido que no estén registradas y lo guarda si hubo cambios o si el archivo no existía. Devuelve `false` con el motivo en `error` si la escritura falla. |
| `bool marcarAcceso(const std::string & nombre,std::string & error,const std::string & rutaArchivo=std::string ())` | Marca el proyecto como abierto ahora con una marca de tiempo estrictamente mayor que cualquier otra del registro; si no está registrado y se usa el registro por defecto, lo agrega si su carpeta existe. Devuelve `false` si el nombre es inválido, el proyecto no se encuentra o falla la escritura. |
| `std::vector<std::string> recientes(std::size_t limite=4,const std::string & priorizado=std::string (),const std::string & rutaArchivo=std::string ())` | Devuelve hasta `limite` nombres de proyectos abiertos alguna vez, ordenados del acceso más reciente al más antiguo; si `priorizado` está registrado aparece primero. |
| `void invalidarCache()` | Vacía la caché del registro bajo el mutex para forzar una nueva lectura del archivo. |

## [`Configuracion/Proyecto/RegistroProyectos.cpp`](../../FunshiEngineGL/src/Configuracion/Proyecto/RegistroProyectos.cpp)

### `struct RegistroProyectos::(anónimo)::CacheArchivo`

Caché en memoria del registro de proyectos: ruta del archivo, si existía, fecha de modificación, tamaño, entradas leídas y validez.

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::mutex & mutexCache()` | Devuelve el mutex estático que protege la caché del registro de proyectos. |
| `CacheArchivo & cache()` | Devuelve la instancia estática única de la caché del registro de proyectos. |
| `std::string resolverRutaArchivo(const std::string & rutaArchivo)` | Devuelve `rutaArchivo`, o la ruta por defecto de `proyectos.json` si está vacía. |
| `std::string quitarBarraFinal(std::string s)` | Quita los separadores `/` y `\` finales de una ruta, conservando la raíz (`/` o, en Windows, `C:\`). |
| `std::vector<Entrada> parsearDesdeDisco(const std::string & ruta)` | Lee `proyectos.json` sin caché: valida formato y versión y devuelve las entradas con nombre válido y ruta normalizada, fusionando duplicados por nombre (conserva la última ruta y el mayor `ultimoAcceso`), ordenadas por nombre. Devuelve una lista vacía si el archivo falta o es inválido. |
| `std::vector<Entrada> leerConCache(const std::string & rutaArchivo)` | Devuelve las entradas del registro usando la caché si la ruta, la existencia, la fecha de modificación y el tamaño del archivo no cambiaron; si no, lo vuelve a leer. Toma el mutex de la caché. |

## [`Configuracion/ProyectoInicial.h`](../../FunshiEngineGL/src/Configuracion/ProyectoInicial.h)

### `struct ProyectoInicial::Resolucion`

Resultado de decidir el proyecto inicial al arrancar el editor: nombre del proyecto a abrir (vacío si se debe mostrar el menú para elegir o crear uno) y si es el primer arranque (no existe la configuración general).

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline Resolucion resolver(const std::string & nombrePersistido,const std::string & proyectoCLI,bool hayConfigGeneral)` | Decide el proyecto inicial: si se pasó un proyecto por línea de comandos lo usa y descarta el primer arranque; si no, deja el nombre vacío para que se muestre el menú, sin usar `nombrePersistido`. Marca primer arranque cuando no hay configuración general. |

## [`Configuracion/RutasLog.h`](../../FunshiEngineGL/src/Configuracion/RutasLog.h)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline std::vector<std::string> candidatas(const std::string & raizDatos,const std::string & dirEjecutable,const std::string & dirTemp)` | Devuelve, en orden y sin duplicados, las carpetas `logs` candidatas para escribir registros: bajo la raíz de datos, bajo el directorio del ejecutable y bajo `<dirTemp>/FunshiEngineGL`, omitiendo las bases vacías. |

## [`Configuracion/TemasGuardados.h`](../../FunshiEngineGL/src/Configuracion/TemasGuardados.h)

### `struct TemasGuardados::Tema`

Tema de apariencia guardado por el usuario: nombre visible y perfil de `Apariencia` asociado.

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::string carpetaPorDefecto()` | Devuelve la carpeta por defecto de temas guardados, `Configuraciones/Temas`. |
| `std::string nombreArchivo(const std::string & nombre)` | Convierte el nombre de un tema en nombre de archivo `<nombre>.json`, quitando caracteres de control y los no válidos en rutas y recortando espacios y puntos de los extremos. Devuelve una cadena vacía si no queda nada. |
| `nlohmann::json aJson(const std::string & nombre,const Apariencia & ap)` | Serializa un tema a JSON con `version`, `nombre` y `apariencia` (en el mismo formato que la configuración general, sin `radioDifuminado`). |
| `bool desdeJson(const nlohmann::json & j,const Apariencia & base,Tema & out,std::string & error)` | Construye un tema desde JSON: exige versión entera no mayor que la soportada y un objeto `apariencia`. Los campos ausentes toman el valor de `base`, los colores personalizados se reemplazan completos y `radioDifuminado` se conserva de `base`. Devuelve `false` con el motivo en `error` si el JSON no es válido. |
| `std::vector<Tema> listar(const std::string & carpeta,const Apariencia & base)` | Devuelve los temas `.json` legibles de la carpeta, ordenados por nombre; los que no tienen nombre toman el del archivo y los inválidos se omiten. |
| `bool guardar(const std::string & carpeta,const std::string & nombre,const Apariencia & ap,std::string & error)` | Guarda la apariencia como tema en `<carpeta>/<nombre>.json`. Devuelve `false` con el motivo en `error` si el nombre queda vacío o la escritura falla. |
| `bool eliminar(const std::string & carpeta,const std::string & nombre)` | Borra el archivo del tema con ese nombre en la carpeta. Devuelve `true` solo si el archivo existía y se eliminó. |
| `bool exportar(const std::string & ruta,const std::string & nombre,const Apariencia & ap,std::string & error)` | Escribe la apariencia como tema en la ruta indicada para compartirla. Devuelve `false` con el motivo en `error` si la escritura falla. |
| `bool importar(const std::string & ruta,const Apariencia & base,Tema & out,std::string & error)` | Lee un tema desde la ruta indicada completando los campos ausentes con `base`. Devuelve `false` con el motivo en `error` si no se puede leer o no es un tema válido. |

## [`Configuracion/TemasGuardados.cpp`](../../FunshiEngineGL/src/Configuracion/TemasGuardados.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool escribir(const std::string & ruta,const nlohmann::json & j,std::string & error)` | Escribe el JSON con sangría de 2 espacios en `ruta`, creando los directorios padre. Devuelve `false` con el motivo en `error` si no puede abrir o escribir el archivo. |
| `bool leer(const std::string & ruta,nlohmann::json & j,std::string & error)` | Lee y parsea el JSON de `ruta` en `j`. Devuelve `false` con el motivo en `error` si no puede abrir el archivo o el contenido no es JSON válido. |

## [`Configuracion/UbicacionMotor.h`](../../FunshiEngineGL/src/Configuracion/UbicacionMotor.h)

### `struct UbicacionMotor::Datos`

Ubicación del editor publicada para otras herramientas: raíz `FunshiEngine-DATA` y ruta del ejecutable.

### `struct UbicacionMotor::RegistroHerramienta`

Registro de una herramienta del ecosistema FunshiEngine guardado en `registry/<tool>.json`: identificador (`engine`, `cli`, `assets`, `ai` o `mcp`), versión, ejecutable, raíz de datos, comando de lanzamiento con sus argumentos y transporte (por ejemplo `stdio`).

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::string archivoPorDefecto()` | Devuelve la ruta de `ubicacion-motor.json` en la carpeta de datos por usuario, o una cadena vacía si no hay carpeta de usuario. |
| `std::string directorioRegistro()` | Devuelve la carpeta `registry` dentro de `FUNSHI_HOME`, o una cadena vacía si no se puede resolver. |
| `std::string archivoRegistroHerramienta(const std::string & tool)` | Devuelve la ruta `registry/<tool>.json` del registro de una herramienta, o una cadena vacía si el nombre está vacío o no hay carpeta de registro. |
| `bool anotar(const std::string & archivo,const Datos & datos,std::string & error)` | Escribe de forma atómica en `archivo` la versión, la raíz de datos normalizada y el ejecutable. Devuelve `false` con el motivo en `error` si falta el archivo o la raíz, o si la escritura falla. |
| `bool leer(const std::string & archivo,Datos & datos)` | Lee la ubicación del editor aceptando las claves `dataDir` o `raizDatos` y `executable` o `ejecutable`. Devuelve `false` si el archivo no existe, no es un objeto JSON, no tiene raíz o la raíz no es un directorio existente; en ese caso no modifica `datos`. |
| `bool anotarHerramienta(const std::string & archivo,const RegistroHerramienta & reg,std::string & error)` | Escribe de forma atómica el registro de la herramienta con `schemaVersion`, `tool` y los campos opcionales no vacíos (`version`, `executable`, `dataDir`, `command`, `args`, `transport`). Devuelve `false` con el motivo en `error` si falta el archivo o la herramienta, o si la escritura falla. |
| `bool leerHerramienta(const std::string & archivo,RegistroHerramienta & reg)` | Lee un registro de herramienta; exige la clave `tool` y toma los demás campos si son del tipo esperado. Devuelve `false` sin modificar `reg` si el archivo no existe o no es válido. |
| `bool anotarEsteProceso(std::string & error)` | Publica la ubicación del proceso actual: escribe `registry/engine.json` con versión, ejecutable y raíz de datos, y `ubicacion-motor.json` en la carpeta por usuario. Devuelve `true` si al menos una escritura tuvo éxito; si no, deja el error en `error`. |

## [`Configuracion/UbicacionMotor.cpp`](../../FunshiEngineGL/src/Configuracion/UbicacionMotor.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool escribirJsonAtomico(const std::string & archivo,const nlohmann::json & j,std::string & error)` | Escribe el JSON en `archivo` de forma atómica: crea los directorios padre, escribe en un `.tmp` y lo renombra; si el renombrado falla, borra el destino y lo reintenta. Devuelve `false` con el motivo en `error` si falla. |
