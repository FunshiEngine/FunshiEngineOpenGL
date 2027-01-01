# API Reference — GestorDeArchivos

[Español](GestorDeArchivos.md) · **English** · [Português](GestorDeArchivos.pt.md) · [Русский](GestorDeArchivos.ru.md) · [Deutsch](GestorDeArchivos.de.md) · [日本語](GestorDeArchivos.ja.md)

File system access for the editor's file browser: builds with `std::filesystem` a linked tree of a project's folders and files and offers create, delete, copy, rename and move operations. Includes the `File`/`Carpeta` hierarchy that forms the tree nodes and `Binario`, a wrapper for opening binary files for reading or writing.

Each file of `FunshiEngineGL/src/` is listed with its classes, structs, unions and enums; under each type, a table lists all of its member functions. Functions that do not belong to a type (free, namespace-level or file-internal) are listed at the end of each file.

## [`GestorDeArchivos/Binario.h`](../../FunshiEngineGL/src/GestorDeArchivos/Binario.h)

### `class Binario`

Wrapper of a binary file identified by its path that owns a `std::ofstream` and a `std::ifstream` created on demand for writing or reading. It is not copyable. It can also write to or read from an already open external `std::ostream`/`std::istream` (for example, in memory) that it does not own, with the same bytes as in the file.

| Function | Description |
|---|---|
| `explicit Binario(std::string path)` | Stores the file path without opening any stream. |
| `explicit Binario(std::ostream & salida)` | Uses `salida` as the write stream without owning it, with no path (`getPath()` returns an empty string). The stream must live until `ofCloseBinary()`. |
| `explicit Binario(std::istream & entrada)` | Uses `entrada` as the read stream without owning it, with no path (`getPath()` returns an empty string). The stream must live until `ifCloseBinary()`. |
| `~Binario()` | Closes and frees the write and read streams that have been created. |
| `Binario(const Binario &) = delete` | Deleted copy constructor: `Binario` cannot be copied. |
| `Binario & operator =(const Binario &) = delete` | Deleted copy assignment operator: `Binario` cannot be copied. |
| `std::string getPath()` | Returns the file's path. |
| `bool ofOpenBinary()` | Discards the previous write stream and opens a new one in binary mode, truncating the file. Returns `false` and reports it through `std::cerr` if it cannot be opened; in that case the existing file remains intact. With an external stream it opens nothing and returns whether the stream is in a good state. |
| `bool ifOpenBinary()` | Discards the previous read stream and opens a new one in binary mode. Returns `false` and reports it through `std::cerr` if it cannot be opened. With an external stream it opens nothing and returns whether the stream is in a good state. |
| `void ofCloseBinary()` | Closes the write stream if it exists, without releasing it. With an external stream it flushes it with `flush()` and lets go of it without closing it. |
| `void ifCloseBinary()` | Closes the read stream if it exists, without releasing it. With an external stream it lets go of it without closing it. |
| `std::ofstream * getOfBinariFile()` | Returns the file write stream (owned by `Binario`), or `nullptr` if it was never opened or an external stream is used. |
| `std::ifstream * getIfBinariFile()` | Returns the file read stream (owned by `Binario`), or `nullptr` if it was never opened or an external stream is used. |
| `std::ostream * getSalida()` | Returns the current write stream: the external one or the file one (even if it could not be opened); `nullptr` if there is none. |
| `std::istream * getEntrada()` | Returns the current read stream: the external one or the file one (even if it could not be opened); `nullptr` if there is none. |
| `bool salidaAbierta() const` | Indicates whether there is a usable write stream: the external one or the open file. |
| `bool entradaAbierta() const` | Indicates whether there is a usable read stream: the external one or the open file. |

## [`GestorDeArchivos/Carpeta.h`](../../FunshiEngineGL/src/GestorDeArchivos/Carpeta.h)

### `class Carpeta`

Folder node of the file tree, derived from `File`, with a flag indicating whether it is open (expanded) in the explorer.

| Function | Description |
|---|---|
| `explicit Carpeta(std::string pathName)` | Constructs the folder with its name and leaves it closed. |
| `bool isOpen()` | Returns `true` if the folder is marked as open. |
| `void setStateOpenOrClose(bool open)` | Marks the folder as open or closed. |

## [`GestorDeArchivos/File.h`](../../FunshiEngineGL/src/GestorDeArchivos/File.h)

### `class File`

Base node of the file tree: stores the item name and the path of the folder that contains it. `Carpeta` specializes it for directories.

| Function | Description |
|---|---|
| `explicit File(std::string pathName)` | Constructs the node with its name and an empty containing path. |
| `virtual ~File() = default` | Default virtual destructor. |
| `virtual std::string getPathRoot()` | Returns the path of the folder that contains the item. |
| `virtual std::string getPathName()` | Returns the item's name. |
| `virtual void setPathRoot(std::string pathRoot)` | Assigns the path of the folder that contains the item. |

## [`GestorDeArchivos/GestorDeArchivos.h`](../../FunshiEngineGL/src/GestorDeArchivos/GestorDeArchivos.h)

### `class GestorDeArchivos`

File system manager of the explorer: builds an `ArbolEnlazado<File*>` with the folders and files of a project (without following symbolic links) and runs disk operations with `std::filesystem`. Owns the tree it builds and frees the `File*` of its nodes; it is not copyable.

| Function | Description |
|---|---|
| `void recorrerDir(const std::string & path,Position<File * > * parent)` | Recursively traverses the directory `path` and adds as children of `parent` a `Carpeta` or a `File` per entry, with its containing path. Skips symbolic links and entries with errors, and does nothing if the directory cannot be opened. |
| `void liberarPreOrden(ArbolEnlazado<File * > * arbol,Position<File * > * p)` | Releases in preorder the `File*` of the subtree starting at `p`, without destroying the tree's nodes. |
| `bool compareTreesByPath(ArbolEnlazado<File * > * first,ArbolEnlazado<File * > * second)` | Returns `true` if the two trees have the same structure with equal names and paths at each node; two empty trees are equal. |
| `bool preOrdenNoExaustivo(ArbolEnlazado<File * > * first,ArbolEnlazado<File * > * second,Position<File * > * left,Position<File * > * right)` | Recursively compares in preorder the subtrees of `left` and `right` (name, path, number and order of children) and returns `false` at the first difference. |
| `explicit GestorDeArchivos(std::string pathProyect,std::string rootName="FunshiEngine-DATA")` | Creates an empty tree and builds it from `pathProyect` with `setTreeFilePath`, using `rootName` ("FunshiEngine-DATA" by default) as the root name. |
| `~GestorDeArchivos()` | Frees the `File*` of all nodes and the tree. |
| `GestorDeArchivos(const GestorDeArchivos &) = delete` | Deleted copy constructor: `GestorDeArchivos` cannot be copied. |
| `GestorDeArchivos & operator =(const GestorDeArchivos &) = delete` | Deleted copy assignment operator: `GestorDeArchivos` cannot be copied. |
| `ArbolEnlazado<File * > * getTreeFilePath()` | Returns the current file tree (owned by the manager). |
| `bool setTreeFilePath(const std::string & path,std::string name)` | Rebuilds the tree from `path` with a `Carpeta` root named `name` (or the current name if empty). If the result differs from the previous tree it replaces it, frees the old one and returns `true`; if it is identical it discards the new one and returns `false`. |
| `const std::string & getRootName() const` | Returns the name of the tree's root folder. |
| `bool eliminarCarpeta(const std::string & path)` | Recursively deletes the folder or file at `path`. Returns `true` if there was no error and at least one item was deleted. |
| `bool eliminarArchivo(const std::string & path)` | Deletes the regular file at `path`. Returns `false` if the path is empty, it is not a regular file or the deletion fails. |
| `bool crearCarpeta(const std::string & path)` | Creates the directory at `path`. Returns `false` if the path is empty, it already existed or the system rejects the creation. |
| `bool crearArchivo(const std::string & path,const std::string & contenido)` | Creates or truncates the file at `path` in binary mode and writes `contenido`. Returns `false` if the path is empty or opening or writing fails. |
| `bool copiarCarpeta(const std::string & origen,const std::string & destino)` | Recursively copies `origen` into `destino`, overwriting existing files. Returns `false` if either path is empty, if the target is inside the source or if the copy fails or does not leave a directory at `destino`. |
| `bool copiarArchivo(const std::string & origen,const std::string & destino)` | Copies the file `origen` to `destino`, overwriting it if it exists. Returns `false` if either path is empty or the copy fails. |
| `bool renombrar(const std::string & ruta,const std::string & nuevoNombre)` | Renames the item at `ruta` to `nuevoNombre` within the same folder. Returns `false` if any argument is empty, the name contains `/` or `\`, the destination exists and is a different item, or the rename fails. |
| `bool mover(const std::string & origen,const std::string & destino)` | Moves a file or folder to the full path `destino` with `rename` and, if it fails (for example across volumes), copies and deletes the source. Returns `false` if the source does not exist, the destination already exists, a folder would be moved into itself or the operation fails. |

## [`GestorDeArchivos/GestorDeArchivos.cpp`](../../FunshiEngineGL/src/GestorDeArchivos/GestorDeArchivos.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `bool destinoDentroDelOrigen(const std::filesystem::path & origen,const std::filesystem::path & destino)` | Returns `true` if the target path, lexically normalized, is inside the source path or equals it (component-wise comparison with `rutaBajo`). |
