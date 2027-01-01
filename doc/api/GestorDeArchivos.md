# Referencia de API — GestorDeArchivos

**Español** · [English](GestorDeArchivos.en.md) · [Português](GestorDeArchivos.pt.md) · [Русский](GestorDeArchivos.ru.md) · [Deutsch](GestorDeArchivos.de.md) · [日本語](GestorDeArchivos.ja.md)

Acceso al sistema de archivos para el explorador del editor: construye con `std::filesystem` un árbol enlazado de carpetas y archivos de un proyecto y ofrece operaciones de crear, eliminar, copiar, renombrar y mover. Incluye la jerarquía `File`/`Carpeta` que forma los nodos del árbol y `Binario`, un envoltorio para abrir archivos binarios de lectura o escritura.

Cada archivo de `FunshiEngineGL/src/` aparece con sus clases, structs, uniones y enums; debajo de cada tipo, una tabla con todas sus funciones miembro. Las funciones que no pertenecen a un tipo (libres, de un namespace o internas del archivo) se listan al final de cada archivo.

## [`GestorDeArchivos/Binario.h`](../../FunshiEngineGL/src/GestorDeArchivos/Binario.h)

### `class Binario`

Envoltorio de un archivo binario identificado por su ruta que posee un `std::ofstream` y un `std::ifstream` creados bajo demanda para escribir o leer. No es copiable. También puede escribir o leer sobre un `std::ostream`/`std::istream` externo ya abierto (por ejemplo, en memoria) que no posee, con los mismos bytes que en el archivo.

| Función | Descripción |
|---|---|
| `explicit Binario(std::string path)` | Guarda la ruta del archivo sin abrir ningún flujo. |
| `explicit Binario(std::ostream & salida)` | Usa `salida` como flujo de escritura sin poseerlo, sin ruta (`getPath()` devuelve una cadena vacía). El flujo debe vivir hasta `ofCloseBinary()`. |
| `explicit Binario(std::istream & entrada)` | Usa `entrada` como flujo de lectura sin poseerlo, sin ruta (`getPath()` devuelve una cadena vacía). El flujo debe vivir hasta `ifCloseBinary()`. |
| `~Binario()` | Cierra y libera los flujos de escritura y lectura que estén creados. |
| `Binario(const Binario &) = delete` | Constructor de copia eliminado: `Binario` no se puede copiar. |
| `Binario & operator =(const Binario &) = delete` | Operador de asignación por copia eliminado: `Binario` no se puede copiar. |
| `std::string getPath()` | Devuelve la ruta del archivo. |
| `bool ofOpenBinary()` | Descarta el flujo de escritura anterior y abre uno nuevo en modo binario, truncando el archivo. Devuelve `false` y lo informa por `std::cerr` si no se puede abrir; en ese caso el archivo existente queda intacto. Con un flujo externo no abre nada y devuelve si el flujo está en buen estado. |
| `bool ifOpenBinary()` | Descarta el flujo de lectura anterior y abre uno nuevo en modo binario. Devuelve `false` y lo informa por `std::cerr` si no se puede abrir. Con un flujo externo no abre nada y devuelve si el flujo está en buen estado. |
| `void ofCloseBinary()` | Cierra el flujo de escritura si existe, sin liberarlo. Con un flujo externo lo vacía con `flush()` y lo suelta sin cerrarlo. |
| `void ifCloseBinary()` | Cierra el flujo de lectura si existe, sin liberarlo. Con un flujo externo lo suelta sin cerrarlo. |
| `std::ofstream * getOfBinariFile()` | Devuelve el flujo de escritura de archivo (propiedad de `Binario`), o `nullptr` si nunca se abrió o si se usa un flujo externo. |
| `std::ifstream * getIfBinariFile()` | Devuelve el flujo de lectura de archivo (propiedad de `Binario`), o `nullptr` si nunca se abrió o si se usa un flujo externo. |
| `std::ostream * getSalida()` | Devuelve el flujo de escritura vigente: el externo o el de archivo (aunque no se haya podido abrir); `nullptr` si no hay ninguno. |
| `std::istream * getEntrada()` | Devuelve el flujo de lectura vigente: el externo o el de archivo (aunque no se haya podido abrir); `nullptr` si no hay ninguno. |
| `bool salidaAbierta() const` | Indica si hay un flujo de escritura utilizable: el externo o el archivo abierto. |
| `bool entradaAbierta() const` | Indica si hay un flujo de lectura utilizable: el externo o el archivo abierto. |

## [`GestorDeArchivos/Carpeta.h`](../../FunshiEngineGL/src/GestorDeArchivos/Carpeta.h)

### `class Carpeta`

Nodo de carpeta del árbol de archivos, derivado de `File`, con un indicador de si está abierta (desplegada) en el explorador.

| Función | Descripción |
|---|---|
| `explicit Carpeta(std::string pathName)` | Construye la carpeta con su nombre y la deja cerrada. |
| `bool isOpen()` | Devuelve `true` si la carpeta está marcada como abierta. |
| `void setStateOpenOrClose(bool open)` | Marca la carpeta como abierta o cerrada. |

## [`GestorDeArchivos/File.h`](../../FunshiEngineGL/src/GestorDeArchivos/File.h)

### `class File`

Nodo base del árbol de archivos: guarda el nombre del elemento y la ruta de la carpeta que lo contiene. `Carpeta` lo especializa para directorios.

| Función | Descripción |
|---|---|
| `explicit File(std::string pathName)` | Construye el nodo con su nombre y una ruta contenedora vacía. |
| `virtual ~File() = default` | Destructor virtual por defecto. |
| `virtual std::string getPathRoot()` | Devuelve la ruta de la carpeta que contiene el elemento. |
| `virtual std::string getPathName()` | Devuelve el nombre del elemento. |
| `virtual void setPathRoot(std::string pathRoot)` | Asigna la ruta de la carpeta que contiene el elemento. |

## [`GestorDeArchivos/GestorDeArchivos.h`](../../FunshiEngineGL/src/GestorDeArchivos/GestorDeArchivos.h)

### `class GestorDeArchivos`

Gestor del sistema de archivos del explorador: construye un `ArbolEnlazado<File*>` con las carpetas y archivos de un proyecto (sin seguir enlaces simbólicos) y ejecuta operaciones de disco con `std::filesystem`. Posee el árbol que construye y libera los `File*` de sus nodos; no es copiable.

| Función | Descripción |
|---|---|
| `void recorrerDir(const std::string & path,Position<File * > * parent)` | Recorre recursivamente el directorio `path` y agrega como hijos de `parent` un `Carpeta` o un `File` por entrada, con su ruta contenedora. Omite enlaces simbólicos y entradas con error, y no hace nada si el directorio no se puede abrir. |
| `void liberarPreOrden(ArbolEnlazado<File * > * arbol,Position<File * > * p)` | Libera en preorden los `File*` del subárbol que empieza en `p`, sin destruir los nodos del árbol. |
| `bool compareTreesByPath(ArbolEnlazado<File * > * first,ArbolEnlazado<File * > * second)` | Devuelve `true` si los dos árboles tienen la misma estructura con nombres y rutas iguales en cada nodo; dos árboles vacíos son iguales. |
| `bool preOrdenNoExaustivo(ArbolEnlazado<File * > * first,ArbolEnlazado<File * > * second,Position<File * > * left,Position<File * > * right)` | Compara recursivamente en preorden los subárboles de `left` y `right` (nombre, ruta, cantidad y orden de hijos) y devuelve `false` en la primera diferencia. |
| `explicit GestorDeArchivos(std::string pathProyect,std::string rootName="FunshiEngine-DATA")` | Crea un árbol vacío y lo construye a partir de `pathProyect` con `setTreeFilePath`, usando `rootName` ("FunshiEngine-DATA" por defecto) como nombre de la raíz. |
| `~GestorDeArchivos()` | Libera los `File*` de todos los nodos y el árbol. |
| `GestorDeArchivos(const GestorDeArchivos &) = delete` | Constructor de copia eliminado: `GestorDeArchivos` no se puede copiar. |
| `GestorDeArchivos & operator =(const GestorDeArchivos &) = delete` | Operador de asignación por copia eliminado: `GestorDeArchivos` no se puede copiar. |
| `ArbolEnlazado<File * > * getTreeFilePath()` | Devuelve el árbol de archivos actual (propiedad del gestor). |
| `bool setTreeFilePath(const std::string & path,std::string name)` | Reconstruye el árbol desde `path` con una raíz `Carpeta` llamada `name` (o el nombre actual si está vacío). Si el resultado difiere del árbol anterior lo reemplaza, libera el viejo y devuelve `true`; si es idéntico descarta el nuevo y devuelve `false`. |
| `const std::string & getRootName() const` | Devuelve el nombre de la carpeta raíz del árbol. |
| `bool eliminarCarpeta(const std::string & path)` | Elimina recursivamente la carpeta o archivo de `path`. Devuelve `true` si no hubo error y se borró al menos un elemento. |
| `bool eliminarArchivo(const std::string & path)` | Elimina el archivo regular de `path`. Devuelve `false` si la ruta está vacía, no es un archivo regular o falla el borrado. |
| `bool crearCarpeta(const std::string & path)` | Crea el directorio de `path`. Devuelve `false` si la ruta está vacía, ya existía o el sistema rechaza la creación. |
| `bool crearArchivo(const std::string & path,const std::string & contenido)` | Crea o trunca el archivo de `path` en modo binario y escribe `contenido`. Devuelve `false` si la ruta está vacía o falla la apertura o la escritura. |
| `bool copiarCarpeta(const std::string & origen,const std::string & destino)` | Copia recursivamente `origen` en `destino`, sobrescribiendo archivos existentes. Devuelve `false` si alguna ruta está vacía, si el destino está dentro del origen o si la copia falla o no deja un directorio en `destino`. |
| `bool copiarArchivo(const std::string & origen,const std::string & destino)` | Copia el archivo `origen` en `destino`, sobrescribiéndolo si existe. Devuelve `false` si alguna ruta está vacía o la copia falla. |
| `bool renombrar(const std::string & ruta,const std::string & nuevoNombre)` | Renombra el elemento de `ruta` a `nuevoNombre` dentro de la misma carpeta. Devuelve `false` si algún argumento está vacío, el nombre contiene `/` o `\`, el destino existe y es otro elemento, o falla el renombre. |
| `bool mover(const std::string & origen,const std::string & destino)` | Mueve un archivo o carpeta a la ruta completa `destino` con `rename` y, si falla (por ejemplo entre volúmenes), copia y borra el origen. Devuelve `false` si el origen no existe, el destino ya existe, una carpeta se movería dentro de sí misma o falla la operación. |

## [`GestorDeArchivos/GestorDeArchivos.cpp`](../../FunshiEngineGL/src/GestorDeArchivos/GestorDeArchivos.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool destinoDentroDelOrigen(const std::filesystem::path & origen,const std::filesystem::path & destino)` | Devuelve `true` si la ruta de destino, normalizada léxicamente, está dentro de la ruta de origen o coincide con ella (comparación por componentes con `rutaBajo`). |
