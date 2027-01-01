# Referencia de API — ControlVersiones

**Español** · [English](ControlVersiones.en.md) · [Português](ControlVersiones.pt.md) · [Русский](ControlVersiones.ru.md) · [Deutsch](ControlVersiones.de.md) · [日本語](ControlVersiones.ja.md)

Integración del editor con el control de versiones del proyecto mediante el `git` del sistema y la CLI `gh` de GitHub. `GitProyecto` ejecuta las operaciones de forma síncrona y sin interacción por terminal, y `ServicioGit` las ejecuta en un hilo de trabajo y expone al editor copias del estado del repositorio, el remoto y el historial.

Cada archivo de `FunshiEngineGL/src/` aparece con sus clases, structs, uniones y enums; debajo de cada tipo, una tabla con todas sus funciones miembro. Las funciones que no pertenecen a un tipo (libres, de un namespace o internas del archivo) se listan al final de cada archivo.

## [`ControlVersiones/GitProyecto.h`](../../FunshiEngineGL/src/ControlVersiones/GitProyecto.h)

### `struct ControlVersiones::EstadoGit`

Estado del repositorio de la carpeta del proyecto obtenido de `git status`: si es repositorio, si no tiene versiones guardadas, la rama local y la rama remota que sigue, cuántas versiones está adelante y atrás del remoto, y la lista de archivos modificados, nuevos o borrados sin guardar.

| Función | Descripción |
|---|---|
| `int cambios() const` | Devuelve la cantidad de archivos con cambios sin guardar en git (tamaño de `archivos`). |

### `enum ControlVersiones::TipoUrl`

Clasificación de una URL de remoto: `Invalida`, `Https` (http o https sin credenciales), `Ssh` (`ssh://` o la forma corta `usuario@anfitrion:ruta`) y `ConCredenciales` (http/https con usuario y clave incrustados).

### `struct ControlVersiones::EntradaHistorial`

Una entrada del historial de git: hash abreviado, nombre del autor, fecha en formato ISO 8601 y mensaje (asunto).

### `struct ControlVersiones::ResultadoGit`

Resultado de ejecutar un comando de `git` o `gh`: código de salida (-1 si no se ejecutó) y la salida combinada del proceso.

| Función | Descripción |
|---|---|
| `bool ok() const` | Devuelve `true` si el código de salida es 0. |

### `class ControlVersiones::GitProyecto`

Ejecuta de forma síncrona las operaciones de control de versiones sobre la carpeta de un proyecto usando los ejecutables `git` y `gh` del sistema, sin pedir credenciales por terminal. Permite consultar estado, autor e historial, inicializar el repositorio, guardar versiones, configurar el remoto `origin`, subir, traer en avance rápido y crear el repositorio en GitHub.

| Función | Descripción |
|---|---|
| `explicit GitProyecto(std::string carpeta,std::string git="git",std::string gh="gh")` | Crea el objeto para la carpeta de proyecto indicada y los ejecutables de `git` y `gh` a usar (por defecto `git` y `gh` del `PATH`). |
| `bool gitDisponible() const` | Ejecuta `git --version` y devuelve `true` si termina con código 0. |
| `bool ghDisponible() const` | Ejecuta `gh auth status` y devuelve `true` si `gh` está instalado y tiene una sesión iniciada. |
| `const std::string & carpeta() const` | Devuelve la carpeta del proyecto sobre la que opera. |
| `ResultadoGit git(const std::vector<std::string> & args) const` | Ejecuta `git -C <carpeta>` con los argumentos dados y devuelve el código y la salida. Bloquea hasta que el proceso termina. |
| `EstadoGit estado() const` | Ejecuta `git status --porcelain=v1 -b` y devuelve el `EstadoGit` interpretado; si el comando falla devuelve un estado vacío (no repositorio). |
| `std::string raizRepositorio() const` | Devuelve la raíz del repositorio que contiene la carpeta según `git rev-parse --show-toplevel`, o una cadena vacía si la carpeta no está dentro de un repositorio. |
| `bool tieneAutor() const` | Devuelve `true` si `user.name` y `user.email` están configurados y no están vacíos para el repositorio. |
| `ResultadoGit fijarAutor(const std::string & nombre,const std::string & correo) const` | Configura `user.name` y luego `user.email` en el repositorio. Devuelve el resultado del primer comando que falla o el del último. |
| `ResultadoGit iniciar(const std::string & mensaje) const` | Inicializa el repositorio si no existe, fija `main` como rama inicial, crea `.gitignore` y `.gitattributes` si faltan y guarda la primera versión con `mensaje`. Devuelve código 2 si la carpeta está dentro de otro repositorio y 3 si no puede escribir los archivos. |
| `ResultadoGit guardarVersion(const std::string & mensaje) const` | Agrega todos los cambios al índice y, si hay archivos cambiados, crea una versión con `mensaje` (o un mensaje por defecto si está vacío). Sin cambios devuelve código 0 con salida vacía. |
| `ResultadoGit conectarRemoto(const std::string & url) const` | Configura `origin` con `url`, reemplazándolo si ya existe. Devuelve código 2 con un mensaje si la URL es inválida o incluye credenciales. |
| `ResultadoGit subir() const` | Ejecuta `git push -u origin <rama>` con la rama actual. Devuelve código 2 si no hay rama o HEAD está separado. |
| `ResultadoGit traer() const` | Ejecuta `git pull --ff-only`: solo integra cambios por avance rápido y falla si las ramas divergieron. |
| `std::vector<EntradaHistorial> historial(int cantidad) const` | Devuelve las últimas `cantidad` entradas del historial (20 si `cantidad` no es positiva), o una lista vacía si `git log` falla. |
| `ResultadoGit crearEnGitHub(const std::string & nombre,bool privado) const` | Ejecuta `gh repo create` para crear el repositorio `nombre` en GitHub, privado o público, usando la carpeta como origen, registrándolo como `origin` y subiendo el contenido. |
| `ResultadoGit correr(const std::string & programa,const std::vector<std::string> & args) const` | Ejecuta `programa` con `args` en la carpeta del proyecto mediante `Proceso::ejecutar`, con `GIT_TERMINAL_PROMPT=0` y `GH_PROMPT_DISABLED=1`, vuelca la salida a un archivo temporal, la lee y lo borra. Devuelve el código de salida y la salida. Bloquea hasta terminar. |

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `EstadoGit parsearEstado(const std::string & salida)` | Construye un `EstadoGit` a partir de la salida de `git status --porcelain=v1 -b`: interpreta la cabecera de rama y agrega cada ruta con códigos de estado válidos, usando el destino en los renombres y omitiendo los archivos ignorados. Las líneas con otro formato se descartan. |
| `TipoUrl clasificarUrl(const std::string & url)` | Clasifica `url` como `TipoUrl`. Devuelve `Invalida` si está vacía, contiene espacios o le falta anfitrión o ruta, y `ConCredenciales` si una URL http/https incluye `@` en el anfitrión. |
| `std::vector<EntradaHistorial> parsearHistorial(const std::string & salida)` | Convierte la salida de `git log --format=%h%x1f%an%x1f%aI%x1f%s` en una lista de `EntradaHistorial`, separando los campos por el carácter 0x1F y descartando las líneas que no tienen exactamente cuatro campos. |
| `const char * contenidoGitignore()` | Devuelve el contenido inicial del `.gitignore` de un proyecto, que excluye los diagnósticos, la papelera, `imgui.ini`, el historial de deshacer y las imágenes de `Memory/`, y los archivos `*.tmp`. |
| `const char * contenidoGitattributes()` | Devuelve el contenido inicial del `.gitattributes` de un proyecto, que marca como binarios las bases de datos de escena, imágenes, audio, modelos y fuentes, y fija fin de línea LF para los archivos `.fnep`. |

## [`ControlVersiones/GitProyecto.cpp`](../../FunshiEngineGL/src/ControlVersiones/GitProyecto.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::string sinFinDeLinea(std::string s)` | Devuelve la cadena recibida sin los saltos de línea, retornos de carro y espacios finales. |
| `bool empiezaCon(const std::string & s,const char * prefijo)` | Devuelve `true` si `s` comienza con el prefijo indicado. |
| `int numeroTras(const std::string & s,const char * clave)` | Busca `clave` dentro de `s` y devuelve el entero decimal formado por los dígitos que la siguen; devuelve 0 si la clave no aparece o no la sigue ningún dígito. |
| `void leerCabecera(const std::string & linea,EstadoGit & e)` | Interpreta la línea de cabecera `## ...` de `git status --porcelain=v1 -b` y completa en `e` la rama local, la rama remota seguida, la cantidad de versiones adelante y atrás, el indicador de repositorio sin versiones y el caso de HEAD separado (rama `HEAD`). |
| `std::string archivoTemporal()` | Genera una ruta única en el directorio temporal del sistema (o en el directorio actual si no se puede obtener) para volcar la salida de un proceso, usando un contador atómico estático. |
| `std::string leerArchivo(const std::string & ruta)` | Lee en modo binario el archivo de `ruta` y devuelve su contenido completo; devuelve una cadena vacía si no se puede abrir. |
| `bool escribirSiFalta(const fs::path & ruta,const char * contenido)` | Crea el archivo de `ruta` con `contenido` solo si todavía no existe. Devuelve `true` si el archivo ya existía o se escribió correctamente, y `false` si la escritura falló. |

## [`ControlVersiones/ServicioGit.h`](../../FunshiEngineGL/src/ControlVersiones/ServicioGit.h)

### `struct ControlVersiones::InfoGit`

Instantánea del repositorio que consume el editor: disponibilidad de `git` y `gh`, si hay autor configurado, la URL de `origin`, el `EstadoGit` y las últimas entradas del historial.

### `class ControlVersiones::ServicioGit`

Ejecuta operaciones de `GitProyecto` en un hilo de trabajo, una a la vez, y deja al hilo del editor copias protegidas por mutex de la última `InfoGit` y del último `ResultadoGit`. Un contador de operaciones terminadas permite detectar resultados nuevos.

| Función | Descripción |
|---|---|
| `ServicioGit() = default` | Constructor por defecto: sin carpeta, sin hilo y sin operación en curso. |
| `~ServicioGit()` | Espera a que termine el hilo de trabajo en curso antes de destruir el servicio. |
| `ServicioGit(const ServicioGit &) = delete` | Constructor de copia eliminado: `ServicioGit` no se puede copiar. |
| `ServicioGit & operator =(const ServicioGit &) = delete` | Operador de asignación por copia eliminado: `ServicioGit` no se puede copiar. |
| `void fijarCarpeta(const std::string & carpeta)` | Espera a que termine la operación en curso, cambia la carpeta del proyecto y reinicia bajo el mutex la información y el último resultado. |
| `const std::string & carpeta() const` | Devuelve la carpeta del proyecto configurada. |
| `bool ocupado() const` | Devuelve `true` mientras hay una operación ejecutándose en el hilo de trabajo. |
| `bool pedir(std::function<ResultadoGit (const GitProyecto &)> operacion)` | Lanza un hilo que ejecuta `operacion` sobre un `GitProyecto` de la carpeta (si no es nula), relee la `InfoGit` y publica ambos bajo el mutex, incrementando el contador de terminadas. Devuelve `false` sin hacer nada si no hay carpeta o ya hay una operación en curso. |
| `bool refrescar()` | Pide una operación vacía que solo relee la información del repositorio. Devuelve `false` si no hay carpeta o el servicio está ocupado. |
| `InfoGit info() const` | Devuelve una copia de la última `InfoGit` leída, tomando el mutex. |
| `ResultadoGit ultimoResultado() const` | Devuelve una copia del resultado de la última operación (código -1 y salida vacía si no hubo ninguna), tomando el mutex. |
| `unsigned terminadas() const` | Devuelve la cantidad de operaciones terminadas; su cambio indica que hay información nueva. |
| `void esperar()` | Hace `join` del hilo de trabajo si es joinable, bloqueando hasta que termine. |
| `static InfoGit leerInfo(const GitProyecto & git)` | Arma una `InfoGit` consultando disponibilidad de `git` y `gh`, estado, autor, URL de `origin` y las últimas 20 entradas del historial; se detiene antes si `git` no está disponible o la carpeta no es repositorio, y omite el historial si no hay versiones. |
