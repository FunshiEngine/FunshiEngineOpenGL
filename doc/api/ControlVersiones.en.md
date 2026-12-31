# API Reference — ControlVersiones

[Español](ControlVersiones.md) · **English** · [Português](ControlVersiones.pt.md) · [Русский](ControlVersiones.ru.md) · [Deutsch](ControlVersiones.de.md) · [日本語](ControlVersiones.ja.md)

Integration of the editor with the project's version control through the system `git` and GitHub's `gh` CLI. `GitProyecto` runs the operations synchronously and without terminal interaction, and `ServicioGit` runs them on a worker thread and exposes to the editor copies of the repository, remote and history state.

Each file of `FunshiEngineGL/src/` is listed with its classes, structs, unions and enums; under each type, a table lists all of its member functions. Functions that do not belong to a type (free, namespace-level or file-internal) are listed at the end of each file.

## [`ControlVersiones/GitProyecto.h`](../../FunshiEngineGL/src/ControlVersiones/GitProyecto.h)

### `struct ControlVersiones::EstadoGit`

State of the project folder's repository obtained from `git status`: whether it is a repository, whether it has no saved versions, the local branch and the remote branch it tracks, how many versions it is ahead of and behind the remote, and the list of unsaved modified, new or deleted files.

| Function | Description |
|---|---|
| `int cambios() const` | Returns the number of files with unsaved changes in git (size of `archivos`). |

### `enum ControlVersiones::TipoUrl`

Classification of a remote URL: `Invalida`, `Https` (http or https without credentials), `Ssh` (`ssh://` or the short form `usuario@anfitrion:ruta`) and `ConCredenciales` (http/https with embedded user and password).

### `struct ControlVersiones::EntradaHistorial`

One git history entry: abbreviated hash, author name, date in ISO 8601 format and message (subject).

### `struct ControlVersiones::ResultadoGit`

Result of running a `git` or `gh` command: exit code (-1 if it did not run) and the combined output of the process.

| Function | Description |
|---|---|
| `bool ok() const` | Returns `true` if the exit code is 0. |

### `class ControlVersiones::GitProyecto`

Synchronously runs version control operations on a project folder using the system's `git` and `gh` executables, without prompting for credentials in a terminal. Allows querying the state, author and history, initializing the repository, saving versions, configuring the `origin` remote, pushing, fast-forward pulling, and creating the repository on GitHub.

| Function | Description |
|---|---|
| `explicit GitProyecto(std::string carpeta,std::string git="git",std::string gh="gh")` | Creates the object for the given project folder and the `git` and `gh` executables to use (by default `git` and `gh` from the `PATH`). |
| `bool gitDisponible() const` | Runs `git --version` and returns `true` if it exits with code 0. |
| `bool ghDisponible() const` | Runs `gh auth status` and returns `true` if `gh` is installed and has a logged-in session. |
| `const std::string & carpeta() const` | Returns the project folder it operates on. |
| `ResultadoGit git(const std::vector<std::string> & args) const` | Runs `git -C <carpeta>` with the given arguments and returns the exit code and output. Blocks until the process finishes. |
| `EstadoGit estado() const` | Runs `git status --porcelain=v1 -b` and returns the parsed `EstadoGit`; if the command fails it returns an empty state (not a repository). |
| `std::string raizRepositorio() const` | Returns the root of the repository containing the folder according to `git rev-parse --show-toplevel`, or an empty string if the folder is not inside a repository. |
| `bool tieneAutor() const` | Returns `true` if `user.name` and `user.email` are configured and non-empty for the repository. |
| `ResultadoGit fijarAutor(const std::string & nombre,const std::string & correo) const` | Configures `user.name` and then `user.email` in the repository. Returns the result of the first command that fails or that of the last one. |
| `ResultadoGit iniciar(const std::string & mensaje) const` | Initializes the repository if it does not exist, sets `main` as the initial branch, creates `.gitignore` and `.gitattributes` if missing and saves the first version with `mensaje`. Returns code 2 if the folder is inside another repository and 3 if it cannot write the files. |
| `ResultadoGit guardarVersion(const std::string & mensaje) const` | Adds all changes to the index and, if there are changed files, creates a version with `mensaje` (or a default message if it is empty). Without changes it returns code 0 with empty output. |
| `ResultadoGit conectarRemoto(const std::string & url) const` | Sets `origin` to `url`, replacing it if it already exists. Returns code 2 with a message if the URL is invalid or includes credentials. |
| `ResultadoGit subir() const` | Runs `git push -u origin <rama>` with the current branch. Returns code 2 if there is no branch or HEAD is detached. |
| `ResultadoGit traer() const` | Runs `git pull --ff-only`: only integrates changes by fast-forward and fails if the branches have diverged. |
| `std::vector<EntradaHistorial> historial(int cantidad) const` | Returns the last `cantidad` entries of the history (20 if `cantidad` is not positive), or an empty list if `git log` fails. |
| `ResultadoGit crearEnGitHub(const std::string & nombre,bool privado) const` | Runs `gh repo create` to create the repository `nombre` on GitHub, private or public, using the folder as the source, registering it as `origin` and pushing the content. |
| `ResultadoGit correr(const std::string & programa,const std::vector<std::string> & args) const` | Runs `programa` with `args` in the project folder through `Proceso::ejecutar`, with `GIT_TERMINAL_PROMPT=0` and `GH_PROMPT_DISABLED=1`, dumps the output to a temporary file, reads it and deletes it. Returns the exit code and the output. Blocks until finished. |

### Free and internal functions

| Function | Description |
|---|---|
| `EstadoGit parsearEstado(const std::string & salida)` | Builds an `EstadoGit` from the output of `git status --porcelain=v1 -b`: parses the branch header and adds each path with valid status codes, using the destination for renames and skipping ignored files. Lines with another format are discarded. |
| `TipoUrl clasificarUrl(const std::string & url)` | Classifies `url` as a `TipoUrl`. Returns `Invalida` if it is empty, contains spaces or lacks a host or path, and `ConCredenciales` if an http/https URL includes `@` in the host. |
| `std::vector<EntradaHistorial> parsearHistorial(const std::string & salida)` | Converts the output of `git log --format=%h%x1f%an%x1f%aI%x1f%s` into a list of `EntradaHistorial`, splitting the fields by the 0x1F character and discarding lines that do not have exactly four fields. |
| `const char * contenidoGitignore()` | Returns the initial content of a project's `.gitignore`, which excludes diagnostics, the trash, `imgui.ini`, the undo history and the images in `Memory/`, and `*.tmp` files. |
| `const char * contenidoGitattributes()` | Returns the initial content of a project's `.gitattributes`, which marks scene databases, images, audio, models and fonts as binary, and sets LF line endings for `.fnep` files. |

## [`ControlVersiones/GitProyecto.cpp`](../../FunshiEngineGL/src/ControlVersiones/GitProyecto.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `std::string sinFinDeLinea(std::string s)` | Returns the received string without trailing line feeds, carriage returns and spaces. |
| `bool empiezaCon(const std::string & s,const char * prefijo)` | Returns `true` if `s` starts with the given prefix. |
| `int numeroTras(const std::string & s,const char * clave)` | Searches for `clave` inside `s` and returns the decimal integer formed by the digits that follow it; returns 0 if the key does not appear or no digit follows it. |
| `void leerCabecera(const std::string & linea,EstadoGit & e)` | Parses the `## ...` header line of `git status --porcelain=v1 -b` and fills in `e` the local branch, the tracked remote branch, the number of versions ahead and behind, the indicator of a repository without versions and the detached HEAD case (branch `HEAD`). |
| `std::string archivoTemporal()` | Generates a unique path in the system's temporary directory (or in the current directory if it cannot be obtained) for dumping a process's output, using a static atomic counter. |
| `std::string leerArchivo(const std::string & ruta)` | Reads the file at `ruta` in binary mode and returns its whole content; returns an empty string if it cannot be opened. |
| `bool escribirSiFalta(const fs::path & ruta,const char * contenido)` | Creates the file at `ruta` with `contenido` only if it does not exist yet. Returns `true` if the file already existed or was written correctly, and `false` if the write failed. |

## [`ControlVersiones/ServicioGit.h`](../../FunshiEngineGL/src/ControlVersiones/ServicioGit.h)

### `struct ControlVersiones::InfoGit`

Repository snapshot consumed by the editor: availability of `git` and `gh`, whether an author is configured, the URL of `origin`, the `EstadoGit` and the latest history entries.

### `class ControlVersiones::ServicioGit`

Runs `GitProyecto` operations on a worker thread, one at a time, and leaves the editor thread mutex-protected copies of the latest `InfoGit` and the latest `ResultadoGit`. A counter of completed operations allows detecting new results.

| Function | Description |
|---|---|
| `ServicioGit() = default` | Default constructor: no folder, no thread and no operation in progress. |
| `~ServicioGit()` | Waits for the current worker thread to finish before destroying the service. |
| `ServicioGit(const ServicioGit &) = delete` | Deleted copy constructor: `ServicioGit` cannot be copied. |
| `ServicioGit & operator =(const ServicioGit &) = delete` | Deleted copy assignment operator: `ServicioGit` cannot be copied. |
| `void fijarCarpeta(const std::string & carpeta)` | Waits for the current operation to finish, changes the project folder and resets, under the mutex, the information and the last result. |
| `const std::string & carpeta() const` | Returns the configured project folder. |
| `bool ocupado() const` | Returns `true` while there is an operation running on the worker thread. |
| `bool pedir(std::function<ResultadoGit (const GitProyecto &)> operacion)` | Launches a thread that runs `operacion` on a `GitProyecto` of the folder (if it is not null), rereads the `InfoGit` and publishes both under the mutex, incrementing the finished counter. Returns `false` without doing anything if there is no folder or there is already an operation in progress. |
| `bool refrescar()` | Requests an empty operation that only rereads the repository information. Returns `false` if there is no folder or the service is busy. |
| `InfoGit info() const` | Returns a copy of the last `InfoGit` read, taking the mutex. |
| `ResultadoGit ultimoResultado() const` | Returns a copy of the result of the last operation (code -1 and empty output if there was none), acquiring the mutex. |
| `unsigned terminadas() const` | Returns the number of finished operations; a change in it indicates that there is new information. |
| `void esperar()` | Calls `join` on the worker thread if it is joinable, blocking until it finishes. |
| `static InfoGit leerInfo(const GitProyecto & git)` | Builds an `InfoGit` by querying the availability of `git` and `gh`, status, author, `origin` URL and the last 20 history entries; stops earlier if `git` is not available or the folder is not a repository, and skips the history if there are no versions. |
