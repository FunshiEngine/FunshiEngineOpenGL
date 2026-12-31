# Referencia de API — Inspeccion

**Español** · [English](Inspeccion.en.md) · [Português](Inspeccion.pt.md) · [Русский](Inspeccion.ru.md) · [Deutsch](Inspeccion.de.md) · [日本語](Inspeccion.ja.md)

API de inspección y edición de escenas sin interfaz gráfica, usada por la CLI y por pruebas sin ventana. Define el contrato `IApiEscena` con vistas de objetos, componentes y variables, su implementación sobre el registro de la escena y el gestor de comandos del editor (de modo que cada cambio se puede deshacer), el catálogo de propiedades legibles y escribibles de cada tipo de componente y la conversión entre valores y texto.

Cada archivo de `FunshiEngineGL/src/` aparece con sus clases, structs, uniones y enums; debajo de cada tipo, una tabla con todas sus funciones miembro. Las funciones que no pertenecen a un tipo (libres, de un namespace o internas del archivo) se listan al final de cada archivo.

## [`Inspeccion/ApiEscena.h`](../../FunshiEngineGL/src/Inspeccion/ApiEscena.h)

### `struct MotorInspeccion::FiltroObjetos`

Filtro combinable para listar objetos de la escena: tipo de componente (nombre canónico o alias), etiqueta exacta, nombre exacto o parcial, id exacto, tipo de objeto y límite de resultados (0 sin límite). Los campos vacíos no filtran.

### `struct MotorInspeccion::VistaObjeto`

Resumen de un objeto de la escena: id, nombre, etiqueta, tipo de objeto, id del padre (0 en la raíz), posiciones global y local y cantidad de componentes.

### `struct MotorInspeccion::VistaVariable`

Variable de un componente expuesta por la API: nombre, nombre del tipo de valor y valor actual en texto.

### `struct MotorInspeccion::VistaComponente`

Componente de un objeto expuesto por la API: tipo canónico, etiqueta legible y lista de variables con sus valores.

### `class MotorInspeccion::IApiEscena`

Interfaz pública para inspeccionar y modificar una escena sin GUI: listar y consultar objetos, leer componentes y variables, crear objetos, cambiar etiquetas, agregar y quitar componentes, asignar variables desde texto, consultar posiciones y guardar o cargar la escena. La implementa `InspeccionEscena`; los métodos que modifican devuelven `false` con el motivo en `error` sin dejar cambios a medias.

| Función | Descripción |
|---|---|
| `virtual ~IApiEscena() = default` | Destructor virtual por defecto. |
| `virtual std::vector<VistaObjeto> listarObjetos(const FiltroObjetos & filtro) = 0` | Método virtual puro: devuelve las vistas de los objetos de la escena que cumplen `filtro`. |
| `virtual std::optional<VistaObjeto> objetoPorId(int id) = 0` | Método virtual puro: devuelve la vista del objeto con el id dado, o `std::nullopt` si no existe. |
| `virtual std::vector<VistaComponente> componentesDe(int idObjeto) = 0` | Método virtual puro: devuelve los componentes de un objeto con sus variables y valores; con id 0 devuelve las propiedades de la escena y, si el objeto no existe, una lista vacía. |
| `virtual std::vector<std::string> tiposDeComponente() = 0` | Método virtual puro: devuelve los nombres canónicos de los tipos de componente que se pueden agregar. |
| `virtual bool crearObjeto(const std::string & nombre,int idPadre,int & idCreado,std::string & error) = 0` | Método virtual puro: crea un objeto simple con `nombre` bajo `idPadre` (0 para la raíz) y deja su id en `idCreado`. |
| `virtual bool establecerEtiqueta(int idObjeto,const std::string & etiqueta,std::string & error) = 0` | Método virtual puro: fija la etiqueta de un objeto. |
| `virtual bool crearComponente(int idObjeto,const std::string & tipo,std::string & error) = 0` | Método virtual puro: agrega a un objeto un componente del tipo indicado respetando los prerrequisitos del catálogo de componentes. |
| `virtual bool quitarComponente(int idObjeto,const std::string & tipo,std::string & error) = 0` | Método virtual puro: quita de un objeto el componente del tipo indicado. |
| `virtual bool asignarVariable(int idObjeto,const std::string & tipoComponente,const std::string & variable,const std::string & valor,std::string & error) = 0` | Método virtual puro: escribe una variable de un componente a partir de su valor en texto; con id 0 escribe una propiedad de la escena. |
| `virtual bool posicionGlobal(int idObjeto,std::array<float,3> & xyz) = 0` | Método virtual puro: obtiene en `xyz` la posición global de un objeto. |
| `virtual bool guardarEscena(const std::string & prefijo,std::string & error) = 0` | Método virtual puro: guarda la escena con el prefijo de ruta dado (índice `<prefijo>BBDDObjetos.txt` y binarios en la carpeta `<prefijo>/`). |
| `virtual bool cargarEscena(const std::string & prefijo,std::string & error) = 0` | Método virtual puro: carga la escena guardada con el prefijo de ruta dado. |
| `virtual int version() const = 0` | Método virtual puro: devuelve la versión del contrato de la API. |

## [`Inspeccion/InspeccionEscena.h`](../../FunshiEngineGL/src/Inspeccion/InspeccionEscena.h)

### `class MotorInspeccion::InspeccionEscena`

Implementación de `IApiEscena` sobre un `SceneRegistry`, un `EditorController` y un `SceneSerializer` inyectados, que no crea ni destruye. Las modificaciones se ejecutan como comandos en el gestor del editor y no depende de la GUI ni de la pila gráfica.

| Función | Descripción |
|---|---|
| `InspeccionEscena(SceneRegistry * escena,EditorController * editor,SceneSerializer * serializador=nullptr)` | Guarda los punteros a la escena, al controlador del editor y al serializador (este último opcional). |
| `~InspeccionEscena() override = default` | Destructor por defecto: no libera las dependencias inyectadas. |
| `std::vector<VistaObjeto> listarObjetos(const FiltroObjetos & filtro) override` | Recorre los objetos de la escena tras refrescar su vista y devuelve los que cumplen el filtro por id, etiqueta, nombre, tipo de objeto y componente, hasta el límite indicado. Devuelve una lista vacía si no hay escena o el tipo de componente no existe. |
| `std::optional<VistaObjeto> objetoPorId(int id) override` | Devuelve la vista del objeto con el id dado, o `std::nullopt` si no existe. |
| `std::vector<VistaComponente> componentesDe(int idObjeto) override` | Devuelve cada componente del objeto (o de la raíz con id 0, solo los marcados como exclusivos de la raíz) con su etiqueta del catálogo y sus variables leídas a texto según `CatalogoPropiedades`. Devuelve una lista vacía si el objeto no existe o no tiene componentes. |
| `std::vector<std::string> tiposDeComponente() override` | Devuelve los nombres canónicos de todos los descriptores de `CatalogoComponentes`. |
| `bool crearObjeto(const std::string & nombre,int idPadre,int & idCreado,std::string & error) override` | Crea un objeto simple con `GameObjectFactory` y lo agrega a la escena bajo el padre indicado mediante un `CrearObjetoComando`; deja el id en `idCreado`. Devuelve `false` si no hay escena o editor, el padre no existe o la creación no produjo un id válido. |
| `bool establecerEtiqueta(int idObjeto,const std::string & etiqueta,std::string & error) override` | Fija la etiqueta del objeto mediante un `EstablecerTagComando`. Devuelve `false` si el objeto o el editor no existen. |
| `bool crearComponente(int idObjeto,const std::string & tipo,std::string & error) override` | Crea el componente del tipo indicado y lo agrega con un `AgregarComponenteComando`. Devuelve `false` si el objeto o el tipo no existen, el componente es exclusivo de la raíz, el objeto ya tiene ese componente o un colisionador, no se cumple el prerrequisito o la creación falla. |
| `bool quitarComponente(int idObjeto,const std::string & tipo,std::string & error) override` | Quita el componente del tipo indicado con un `QuitarComponenteComando`. Devuelve `false` si el objeto o el tipo no existen, el objeto no tiene ese componente o el componente es exclusivo de la raíz. |
| `bool asignarVariable(int idObjeto,const std::string & tipoComponente,const std::string & variable,const std::string & valor,std::string & error) override` | Valida el texto con la propiedad del catálogo y aplica el valor con un `AjustarVariableComando`. Devuelve `false` si el objeto, el componente o la variable no existen, si con id 0 el componente no es de la escena, si el texto no es válido o si el componente rechaza el valor. |
| `bool posicionGlobal(int idObjeto,std::array<float,3> & xyz) override` | Copia en `xyz` la traslación de la transformación global del objeto. Devuelve `false` si el objeto no existe o no tiene transformación global. |
| `bool guardarEscena(const std::string & prefijo,std::string & error) override` | Crea la carpeta `prefijo`, guarda la escena con el serializador y comprueba que se haya escrito el índice. Devuelve `false` si no hay serializador o falla la creación de la carpeta o el guardado. |
| `bool cargarEscena(const std::string & prefijo,std::string & error) override` | Carga la escena desde `<prefijo>BBDDObjetos.txt` y la carpeta `prefijo` con el serializador. Devuelve `false` si no hay serializador, no existe el índice o la carga falla. |
| `int version() const override` | Devuelve `versionApiEscena`. |
| `GameObject * objetoPorIdInterno(int id) const` | Devuelve el objeto de la escena con el id dado, o `nullptr` si no hay escena o el id no es positivo. |
| `GameObject * raizSiEsEscena(int id) const` | Devuelve la raíz de la escena si `id` es 0 y hay escena; en otro caso `nullptr`. |
| `VistaObjeto vistaDe(GameObject * objeto) const` | Construye la `VistaObjeto` de un objeto: id, nombre, etiqueta, tipo de objeto, id del padre, posiciones local y global y cantidad de componentes. |
| `std::string canonicalizarTipo(const std::string & tipo) const` | Devuelve el nombre canónico de un tipo de componente resolviendo los alias de `CatalogoComponentes`, o una cadena vacía si el tipo no existe. |

## [`Inspeccion/InspeccionEscena.cpp`](../../FunshiEngineGL/src/Inspeccion/InspeccionEscena.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::string minusculas(const std::string & texto)` | Devuelve una copia de `texto` convertida a minúsculas con `std::tolower`. |
| `bool coincideNombre(const std::string & texto,const std::string & patron,bool parcial)` | Compara un nombre con un patrón sin distinguir mayúsculas: igualdad exacta o, si `parcial` es verdadero, que el texto contenga el patrón. |

## [`Inspeccion/PropiedadesComponentes.h`](../../FunshiEngineGL/src/Inspeccion/PropiedadesComponentes.h)

### `struct MotorInspeccion::DefPropiedad`

Variable de un componente accesible por la API: nombre estable, etiqueta, `TipoValor`, valores admitidos para enumeraciones, funciones para leer a texto, validar texto y escribir mediante los getters y setters públicos del componente, rango opcional y valor por defecto en texto.

### `class MotorInspeccion::CatalogoPropiedades`

Catálogo singleton de las variables expuestas por cada tipo de componente, indexado por nombre canónico. Es la fuente que consultan `InspeccionEscena` y la CLI para leer y escribir variables.

| Función | Descripción |
|---|---|
| `static const CatalogoPropiedades & instancia()` | Devuelve la instancia única del catálogo, construida en el primer uso. |
| `const std::vector<DefPropiedad> * de(const std::string & tipo) const` | Devuelve las propiedades del tipo de componente indicado, o `nullptr` si ese tipo no expone variables. |
| `const DefPropiedad * buscar(const std::string & tipo,const std::string & variable) const` | Busca dentro de un tipo de componente la propiedad cuyo nombre coincide con `variable` sin distinguir mayúsculas. Devuelve `nullptr` si el tipo o la variable no existen. |
| `const std::vector<std::string> & tipos() const` | Devuelve los tipos de componente que exponen variables, en orden alfabético. |
| `CatalogoPropiedades()` | Registra las propiedades de todas las familias de componentes (escena, física, render, interfaz y efectos) y ordena alfabéticamente la lista de tipos. |
| `void registrar(const std::string & tipo,std::vector<DefPropiedad> propiedades)` | Asocia la lista de propiedades al tipo de componente; si la lista está vacía no registra nada. |
| `void registrarEscena()` | Registra las propiedades de los componentes de escena: `Transform`, `Light`, `CameraComponent`, `Color`, `Grid`, `Skybox` y `PropiedadesEscena`. |
| `void registrarFisica()` | Registra las propiedades de `RigidBody` y de los colisionadores (`EsfereCollider`, `CubeCollider`, `CapsuleCollider`, `MallaCollider`, `TilemapCollider` y `TerrenoCollider`), estos con sus propiedades visuales comunes. |
| `void registrarRender()` | Registra las propiedades de los componentes de render y animación: `Material`, `SocketHueso`, `EmisorParticulas`, `Materiales`, `SpriteRenderer`, `Animador2D`, `Model`, `Tilemap`, `Terreno`, `AnimadorTransform` y `AnimadorEsqueletico`. |
| `void registrarInterfaz()` | Registra las propiedades de `AudioSource`, `Musica`, `InterfaceComponent`, `Canvas` y `Script`. |
| `void registrarEfectos()` | Registra las propiedades escalares de `EfectoPantalla`, como el shader del proyecto y el modo de fijación. |

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `DefPropiedad conMinimo(DefPropiedad propiedad,float minimo)` | Devuelve la propiedad con un mínimo admitido; los valores menores se rechazan al validar y escribir. |
| `DefPropiedad conRango(DefPropiedad propiedad,float minimo,float maximo)` | Devuelve la propiedad con un rango `[minimo, maximo]` admitido; los valores fuera de él o no finitos se rechazan al validar y escribir. |
| `DefPropiedad conDefecto(DefPropiedad propiedad,std::string texto)` | Devuelve la propiedad con `porDefecto` igual a `texto`. |

## [`Inspeccion/PropiedadesComponentes.cpp`](../../FunshiEngineGL/src/Inspeccion/PropiedadesComponentes.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `DefPropiedad aplicarRango(DefPropiedad p)` | Envuelve `validar` y `escribir` de la propiedad con una comprobación de rango: el texto debe ser un flotante finito dentro del mínimo y el máximo definidos; si no, la operación falla con el motivo en `error`. |

## [`Inspeccion/PropiedadesComponentesDetalle.h`](../../FunshiEngineGL/src/Inspeccion/PropiedadesComponentesDetalle.h)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `template<typename T> DefPropiedad propiedadFlotante(std::string nombre,std::string etiqueta,std::function<float (T *)> getter,std::function<void (T *,float)> setter)` | Crea una propiedad flotante para el componente `T` a partir de un getter y un setter: lee con `textoFlotante` y valida y escribe con `leerFlotante`. |
| `template<typename T> DefPropiedad propiedadFlotanteValidado(std::string nombre,std::string etiqueta,std::function<float (T *)> getter,std::function<bool (T *,float)> setter)` | Crea una propiedad flotante cuyo setter devuelve `bool`; si el componente rechaza el valor, `escribir` falla con el mensaje "el motor rechazo el valor". |
| `template<typename T> DefPropiedad propiedadBooleana(std::string nombre,std::string etiqueta,std::function<bool (T *)> getter,std::function<void (T *,bool)> setter)` | Crea una propiedad booleana para el componente `T` que se lee y escribe como `true`/`false` (también acepta `1`/`0`). |
| `template<typename T> DefPropiedad propiedadEntera(std::string nombre,std::string etiqueta,std::function<int (T *)> getter,std::function<void (T *,int)> setter)` | Crea una propiedad entera para el componente `T` que se lee con `textoEntero` y se valida y escribe con `leerEntero`. |
| `template<typename T> DefPropiedad propiedadTexto(std::string nombre,std::string etiqueta,std::function<std::string (T *)> getter,std::function<void (T *,const std::string &)> setter)` | Crea una propiedad de texto para el componente `T`; cualquier texto es válido y se pasa tal cual al setter. |
| `template<typename T> DefPropiedad propiedadEnumeracion(std::string nombre,std::string etiqueta,std::vector<std::string> admitidos,std::function<int (T *)> getter,std::function<void (T *,int)> setter)` | Crea una propiedad de enumeración que se lee y escribe por el nombre de su valor en `admitidos`; si el entero leído está fuera de rango se muestra su número, y los textos no admitidos fallan con la lista de valores válidos. |
| `template<typename T> DefPropiedad propiedadVec2(std::string nombre,std::string etiqueta,std::function<std::array<float,2> (T *)> getter,std::function<void (T *,float,float)> setter)` | Crea una propiedad `Vec2` para el componente `T` que se lee como dos números separados por espacio y se escribe con `leerVec2`. |
| `template<typename T> DefPropiedad propiedadVec3(std::string nombre,std::string etiqueta,std::function<std::array<float,3> (T *)> getter,std::function<void (T *,float,float,float)> setter)` | Crea una propiedad `Vec3` para el componente `T` que se lee como tres números separados por espacio y se escribe con `leerVec3`. |
| `template<typename T> DefPropiedad propiedadVec4(std::string nombre,std::string etiqueta,std::function<std::array<float,4> (T *)> getter,std::function<void (T *,float,float,float,float)> setter)` | Crea una propiedad `Vec4` para el componente `T` que se lee como cuatro números separados por espacio y se escribe con `leerVec4`. |
| `std::vector<DefPropiedad> propiedadesCapasTerreno()` | Devuelve las propiedades de capas del `Terreno`: `layerCount`, `blendContrast` y `layers`, esta última con la lista completa de capas en JSON que al escribirse ajusta la cantidad y los datos de cada capa. |

## [`Inspeccion/PropiedadesComponentesFisica.cpp`](../../FunshiEngineGL/src/Inspeccion/PropiedadesComponentesFisica.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `template<typename T> void agregarVisualesCollider(std::vector<DefPropiedad> & props)` | Agrega a `props` las propiedades visuales comunes de un colisionador `T`: desplazamiento local, visibilidad en la escena, si usa color personalizado y color RGBA. |

## [`Inspeccion/PropiedadesTerreno.cpp`](../../FunshiEngineGL/src/Inspeccion/PropiedadesTerreno.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `json capasAJson(const Terreno & t)` | Convierte las capas de pintura del terreno en un array JSON con nombre, color, textura, tamaño de textura, mapa normal, fuerza normal y anti-tiling de cada capa. |
| `bool capasDesdeJson(const std::string & texto,const Terreno & t,std::vector<CapaTerreno> & capas,std::string & error)` | Interpreta un array JSON de 1 a `Terreno::kCapasMax` capas; cada campo omitido toma el valor de la capa existente en esa posición o de una capa nueva. Devuelve `false` con el motivo en `error` si el JSON no es una lista válida, una capa no es objeto o un color no tiene tres números. |

## [`Inspeccion/TextoValor.h`](../../FunshiEngineGL/src/Inspeccion/TextoValor.h)

### `enum MotorInspeccion::TipoValor`

Tipos de dato que la API de inspección lee y escribe como texto: `Entero`, `Flotante`, `Booleano`, `Texto`, `Vec2`, `Vec3`, `Vec4` y `Enumeracion`.

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `const char * nombreDeTipoValor(TipoValor tipo)` | Devuelve el nombre legible de un `TipoValor`, o `"Desconocido"` si no es reconocido. |
| `std::string textoEntero(int valor)` | Devuelve el entero como texto decimal. |
| `std::string textoFlotante(float valor)` | Devuelve la representación más corta (entre 6 y 9 dígitos significativos) que se vuelve a leer como el mismo `float`; los no finitos se escriben `nan`, `inf` o `-inf`. |
| `std::string textoBooleano(bool valor)` | Devuelve `"true"` o `"false"`. |
| `std::string textoVec2(float x,float y)` | Devuelve los dos flotantes separados por un espacio. |
| `std::string textoVec3(float x,float y,float z)` | Devuelve los tres flotantes separados por espacios. |
| `std::string textoVec4(float x,float y,float z,float w)` | Devuelve los cuatro flotantes separados por espacios. |
| `bool leerEntero(const std::string & texto,int & valor,std::string & error)` | Interpreta el texto recortado como entero decimal. Devuelve `false` con el motivo en `error`, sin tocar `valor`, si está vacío, tiene caracteres sobrantes o excede el rango de `int`. |
| `bool leerFlotante(const std::string & texto,float & valor,std::string & error)` | Interpreta el texto recortado como flotante. Devuelve `false` con el motivo en `error`, sin tocar `valor`, si está vacío, no es numérico o no es finito. |
| `bool leerBooleano(const std::string & texto,bool & valor,std::string & error)` | Interpreta `true`/`1` o `false`/`0` sin distinguir mayúsculas. Devuelve `false` con el motivo en `error` para cualquier otro texto. |
| `bool leerVec2(const std::string & texto,float & x,float & y,std::string & error)` | Interpreta exactamente dos flotantes separados por espacios, comas o punto y coma. Devuelve `false` con el motivo si la cantidad o algún número no es válido. |
| `bool leerVec3(const std::string & texto,float & x,float & y,float & z,std::string & error)` | Interpreta exactamente tres flotantes separados por espacios, comas o punto y coma. Devuelve `false` con el motivo si la cantidad o algún número no es válido. |
| `bool leerVec4(const std::string & texto,float & x,float & y,float & z,float & w,std::string & error)` | Interpreta exactamente cuatro flotantes separados por espacios, comas o punto y coma. Devuelve `false` con el motivo si la cantidad o algún número no es válido. |

## [`Inspeccion/TextoValor.cpp`](../../FunshiEngineGL/src/Inspeccion/TextoValor.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::string recortar(const std::string & texto)` | Devuelve `texto` sin los espacios en blanco iniciales y finales. |
| `std::vector<std::string> separarNumeros(const std::string & texto)` | Divide `texto` en partes separadas por espacios, comas o punto y coma, descartando separadores repetidos. |
