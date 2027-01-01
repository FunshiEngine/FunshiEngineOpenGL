/*
    FunshiEngineGL - Motor de juegos 3D con OpenGL e ImGui
    Copyright 2026 Gianfranco Ivan Enrique

    Licensed under the Apache License, Version 2.0 (the "License");
    you may not use this file except in compliance with the License.
    You may obtain a copy of the License at

        http://www.apache.org/licenses/LICENSE-2.0

    Unless required by applicable law or agreed to in writing, software
    distributed under the License is distributed on an "AS IS" BASIS,
    WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
    See the License for the specific language governing permissions and
    limitations under the License.

    SPDX-License-Identifier: Apache-2.0
*/

// Windows.h ANTES del header propio (que incluye <filesystem>), para que
// _HAS_STD_BYTE=0 surta efecto antes de que la stdlib defina std::byte.
#if defined(_WIN32)
#define _HAS_STD_BYTE 0
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <commdlg.h>
#include <shlobj.h>
#include <shellapi.h>
#elif defined(__linux__)
#include <cstdio>
#include <sys/wait.h>
#include <unistd.h>
#endif

#include "FileManager.h"

#include <filesystem>

#include "FileSystemWatcher.h"
#include "../GestorDeArchivos/Carpeta.h"
#include "../Herramientas/PathUtils.h"
#include "../Herramientas/TreeGUI/TreeGUI.h"

namespace {
// Busca pre-orden la primera Carpeta cuya ruta completa coincida.
Carpeta* buscarPreOrden(ArbolEnlazado<File*>* arbol,
                        Position<File*>* current,
                        const std::string& ruta) {
    if (!arbol || !current) return nullptr;
    File* elemento = current->getElement();
    if (elemento) {
        // Comparacion de rutas como std::filesystem::path, NO de string crudo:
        // en Windows '/' y '\\' son equivalentes pero la representacion puede
        // diferir segun quien armo la ruta (el arbol vs una ingresada a mano),
        // y string == las trataria como rutas distintas.
        const std::filesystem::path rutaNodo =
            elemento->getPathRoot() + PATH_SEP + elemento->getPathName();
        if (rutaNodo == std::filesystem::path(ruta))
            return dynamic_cast<Carpeta*>(elemento);
    }
    if (arbol->isInternal(current)) {
        Carpeta* encontrado = nullptr;
        TreeIG::forEachChild((TNodo<File*>*)current, [&](Position<File*>* hijo) {
            if (!encontrado) encontrado = buscarPreOrden(arbol, hijo, ruta);
        });
        return encontrado;
    }
    return nullptr;
}
// El arbol y el grid del explorador solo muestran rutas: crear, borrar o mover
// entradas los cambia, escribir el contenido de un archivo no. El vigilante
// del arbol no avisa por escrituras, para no rescanear el proyecto ante cada
// guardado de un build o de un editor externo.
std::unique_ptr<FileSystemWatcher> crearVigilanteArbol(const std::string& raiz) {
    return std::make_unique<FileSystemWatcher>(
        raiz, FileSystemWatcher::INTERVALO_POLLING_DEFECTO, /*vigilarContenido=*/false);
}
} // namespace

FileManager::FileManager(const std::string& pathProyect, const std::string& rootName)
    : pathProyect(pathProyect),
      rootName(rootName.empty() ? "FunshiEngine-DATA" : rootName),
      displayRootName(this->rootName),
      gestor(new GestorDeArchivos(pathProyect, this->rootName)),
      vigilante(pathProyect.empty() ? nullptr : crearVigilanteArbol(pathProyect)) {}

FileManager::~FileManager() = default;

void FileManager::setProyecto(const std::string& nuevoPath, const std::string& nuevoRootName,
                              const std::string& nuevoNombreVisible) {
    const std::string raizNormalizada =
        nuevoRootName.empty() ? std::string("FunshiEngine-DATA") : nuevoRootName;
    const std::string visibleNormalizado =
        nuevoNombreVisible.empty() ? raizNormalizada : nuevoNombreVisible;
    if (pathProyect == nuevoPath && rootName == raizNormalizada &&
        displayRootName == visibleNormalizado) {
        return;
    }
    if (pathProyect == nuevoPath && rootName == raizNormalizada) {
        displayRootName = visibleNormalizado;
        return;
    }
    pathProyect = nuevoPath;
    rootName = raizNormalizada;
    displayRootName = visibleNormalizado;
    if (pathProyect.empty()) {
        vigilante.reset();
    } else {
        std::error_code ec;
        std::filesystem::create_directories(pathProyect, ec);
        vigilante = crearVigilanteArbol(pathProyect);
    }
    gestor->setTreeFilePath(pathProyect, rootName);
    FileSelection* sel = getSelection();
    sel->rutaVisible = pathProyect;
    sel->carpetaActual = nullptr;
    if (gestor->getTreeFilePath() && !gestor->getTreeFilePath()->isEmpty()) {
        Position<File*>* rootPos = gestor->getTreeFilePath()->rootOfTree();
        if (rootPos && rootPos->getElement())
            sel->carpetaActual = dynamic_cast<Carpeta*>(rootPos->getElement());
    }
    sel->navegacionPendiente.clear();
    sel->contadorCambios++;
}

void FileManager::refrescar() {
    FileSelection* sel = getSelection();
    const std::string rutaVisible = sel->rutaVisible;
    // GestorDeArchivos ya comprueba por rutas y solo reconstruye si cambio.
    gestor->setTreeFilePath(pathProyect, rootName);
    // Los punteros al arbol viejo quedaron liberados (o apuntarian a una
    // seleccion caducada): re-resolvemos la carpeta visible por su ruta.
    sel->carpetaActual = nullptr;
    if (!rutaVisible.empty())
        sel->carpetaActual = buscarCarpetaPorRuta(rutaVisible);
    if (!sel->carpetaActual && gestor->getTreeFilePath() && !gestor->getTreeFilePath()->isEmpty()) {
        Position<File*>* rootPos = gestor->getTreeFilePath()->rootOfTree();
        if (rootPos && rootPos->getElement()) {
            sel->carpetaActual = dynamic_cast<Carpeta*>(rootPos->getElement());
            if (sel->carpetaActual) sel->rutaVisible = pathProyect;
        }
    }
}

bool FileManager::huboCambiosExternos() {
    return vigilante ? vigilante->huboCambiosYConsumir() : false;
}

bool FileManager::crearCarpeta(const std::string& ruta) {
    return gestor->crearCarpeta(ruta);
}

bool FileManager::eliminarCarpeta(const std::string& ruta) {
    return gestor->eliminarCarpeta(ruta);
}

bool FileManager::eliminarArchivo(const std::string& ruta) {
    return gestor->eliminarArchivo(ruta);
}

bool FileManager::crearArchivo(const std::string& ruta, const std::string& contenido) {
    return gestor->crearArchivo(ruta, contenido);
}

bool FileManager::copiarCarpeta(const std::string& origen, const std::string& destino) {
    return gestor->copiarCarpeta(origen, destino);
}

bool FileManager::copiarArchivo(const std::string& origen, const std::string& destino) {
    return gestor->copiarArchivo(origen, destino);
}

bool FileManager::renombrar(const std::string& ruta, const std::string& nuevoNombre) {
    return gestor->renombrar(ruta, nuevoNombre);
}

bool FileManager::mover(const std::string& origen, const std::string& destino) {
    return gestor->mover(origen, destino);
}

Carpeta* FileManager::buscarCarpetaPorRuta(const std::string& ruta) {
    ArbolEnlazado<File*>* arbol = gestor->getTreeFilePath();
    if (!arbol || arbol->isEmpty()) return nullptr;
    return buscarPreOrden(arbol, arbol->rootOfTree(), ruta);
}

std::string FileManager::seleccionarCarpetaSistema() {
#if defined(_WIN32)
    BROWSEINFOA bi = { 0 };
    bi.lpszTitle = "Selecciona una carpeta para copiar";
    LPITEMIDLIST pidl = SHBrowseForFolderA(&bi);
    if (pidl != 0) {
        char path[4096];
        const bool ok = SHGetPathFromIDListA(pidl, path) != FALSE;
        CoTaskMemFree(pidl);
        if (ok) return std::string(path);
    }
    return "";
#elif defined(__linux__)
    char buffer[4096];
    FILE* fp = popen("zenity --file-selection --directory 2>/dev/null", "r");
    if (fp) {
        if (fgets(buffer, sizeof(buffer), fp) != NULL) {
            std::string path(buffer);
            path.erase(path.find_last_not_of("\n\r") + 1);
            pclose(fp);
            return path;
        }
        pclose(fp);
    }
    return "";
#endif
}

std::string FileManager::seleccionarArchivoSistema() {
#if defined(_WIN32)
    OPENFILENAMEA ofn;
    CHAR szFile[4096] = { 0 };
    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = NULL;
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = sizeof(szFile);
    ofn.lpstrFilter = "Todos los archivos\0*.*\0";
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;
    if (GetOpenFileNameA(&ofn) == TRUE) return std::string(szFile);
    return "";
#elif defined(__linux__)
    char buffer[4096];
    FILE* fp = popen("zenity --file-selection 2>/dev/null", "r");
    if (fp) {
        if (fgets(buffer, sizeof(buffer), fp) != NULL) {
            std::string path(buffer);
            path.erase(path.find_last_not_of("\n\r") + 1);
            pclose(fp);
            return path;
        }
        pclose(fp);
    }
    return "";
#endif
}

bool FileManager::abrirConAppPredeterminada(const std::string& ruta) {
#if defined(_WIN32)
    return ShellExecuteA(NULL, "open", ruta.c_str(), NULL, NULL, SW_SHOW) > (HINSTANCE)32;
#elif defined(__linux__)
    // fork+exec (sin shell): los nombres de archivo pueden contener comillas o
    // metacaracteres y system() no debe tener los dedos en la command line.
    // xdg-open se desprende solo.
    // Doble fork + waitpid sobre el hijo intermedio para evitar procesos zombie.
    const pid_t pid = ::fork();
    if (pid < 0) return false;
    if (pid == 0) {
        const pid_t nieto = ::fork();
        if (nieto == 0) {
            ::setsid();
            ::execl("/usr/bin/xdg-open", "xdg-open", ruta.c_str(),
                    static_cast<char*>(nullptr));
            _exit(127);
        }
        _exit(nieto >= 0 ? 0 : 1);
    }
    int estado = 0;
    ::waitpid(pid, &estado, 0);
    return true;
#endif
}

bool FileManager::abrirConAppExterna(const std::string& app, const std::string& ruta) {
    if (app.empty() || ruta.empty()) return false;
#if defined(_WIN32)
    const std::string params = "\"" + ruta + "\"";
    return ShellExecuteA(NULL, "open", app.c_str(), params.c_str(), NULL, SW_SHOW) > (HINSTANCE)32;
#elif defined(__linux__)
    // Validar existencia si se indico una ruta directa (con '/').
    if (app.find('/') != std::string::npos && ::access(app.c_str(), X_OK) != 0) {
        return false;
    }
    const long maxFd = ::sysconf(_SC_OPEN_MAX);
    const int limiteFd = (maxFd > 3 && maxFd < 65536) ? static_cast<int>(maxFd) : 1024;
    std::string appCopia = app;
    std::string rutaCopia = ruta;
    char* argv[] = {&appCopia[0], &rutaCopia[0], nullptr};
    const pid_t pid = ::fork();
    if (pid < 0) return false;
    if (pid == 0) {
        const pid_t nieto = ::fork();
        if (nieto == 0) {
            ::setsid();
            for (int fd = 3; fd < limiteFd; ++fd) ::close(fd);
            ::execvp(argv[0], argv);
            _exit(127);
        }
        _exit(nieto >= 0 ? 0 : 1);
    }
    int estado = 0;
    ::waitpid(pid, &estado, 0);
    return true;
#else
    return false;
#endif
}

bool FileManager::listarDirectorio(const std::string& path,
                                   std::vector<EntradaDirectorio>& salida) {
    salida.clear();
    std::error_code ec;
    // No seguir symlinks: pueden apuntar a carpetas del sistema.
    std::filesystem::directory_iterator dirIt(path, ec);
    if (ec) return false;
    const std::filesystem::directory_iterator fin;
    for (; dirIt != fin;) {
        const std::filesystem::directory_entry entrada = *dirIt;
        dirIt.increment(ec);
        if (ec) { ec.clear(); continue; } // entrada con errores: la saltamos

        const std::string nombre = entrada.path().filename().string();
        if (nombre == "." || nombre == "..") continue;
        if (std::filesystem::is_symlink(entrada.symlink_status())) continue;

        EntradaDirectorio e;
        e.nombre = nombre;
        e.ruta = entrada.path().string();
        e.esCarpeta = entrada.is_directory();

        const size_t dot = nombre.find_last_of('.');
        if (!e.esCarpeta && dot != std::string::npos && dot != 0)
            e.extension = nombre.substr(dot);

        salida.push_back(std::move(e));
    }
    return true;
}

std::filesystem::file_time_type FileManager::mtimeDirectorio(const std::string& path) {
    std::error_code ec;
    const std::filesystem::file_time_type mtime =
        std::filesystem::last_write_time(path, ec);
    // Epoch si fallo: el llamador re-scaneara (mtime distinto del cache).
    return ec ? std::filesystem::file_time_type{} : mtime;
}

bool FileManager::esDirectorio(const std::string& path) {
    std::error_code ec;
    return std::filesystem::is_directory(path, ec) && !ec;
}

std::string FileManager::nombreUnico(const std::string& carpetaDestino,
                                     const std::string& nombre) {
    if (nombre.empty()) return nombre;

    std::error_code ec;
    const std::filesystem::path carpeta(carpetaDestino);
    std::filesystem::path candidato = carpeta / nombre;
    if (!std::filesystem::exists(candidato, ec)) return nombre;

    // El nombre va con su extension: "a.txt" -> "a (1).txt". La extension se
    // separa del cuerpo para que el contador quede en el sitio que espera
    // cualquier explorador de archivos.
    const std::string extension = candidato.extension().string();
    const std::string cuerpo = candidato.stem().string();
    for (int i = 1; i < 10000; ++i) {
        const std::string intento =
            cuerpo + " (" + std::to_string(i) + ")" + extension;
        candidato = carpeta / intento;
        if (!std::filesystem::exists(candidato, ec)) return intento;
    }
    // Mil nombres libres no es un caso real: se devuelve el original y la
    // copia fallara porque el destino ya existe.
    return nombre;
}

std::string FileManager::plantillaScript(const std::string& clase, bool esJava) {
    return plantillaScriptLenguaje(clase, esJava ? "java" : "cpp");
}

std::string FileManager::plantillaScriptLenguaje(const std::string& clase,
                                                 const std::string& lenguaje) {
    if (lenguaje == "rust" || lenguaje == "rs") {
        return
            "// Script Rust compilado a cdylib via ABI C de FunshiEngineGL.\n"
            "use funshi_sdk::*;\n"
            "\n"
            "#[derive(Default)]\n"
            "pub struct " + clase + " {\n"
            "    pub velocidad: f32,\n"
            "}\n"
            "\n"
            "impl Comportamiento for " + clase + " {\n"
            "    fn iniciar(&mut self, ctx: &Contexto) {\n"
            "        if self.velocidad == 0.0 { self.velocidad = 5.0; }\n"
            "        ctx.imprimir(\"Script Rust iniciado\");\n"
            "    }\n"
            "\n"
            "    fn actualizar(&mut self, ctx: &Contexto, dt: f32) {\n"
            "        let (mx, my) = ctx.input().eje2d(\"Mover\");\n"
            "        if mx != 0.0 || my != 0.0 {\n"
            "            ctx.propio().trasladar(mx * self.velocidad * dt, 0.0, my * self.velocidad * dt);\n"
            "        }\n"
            "    }\n"
            "}\n"
            "\n"
            "funshi_script!(" + clase + " {\n"
            "    velocidad: f32,\n"
            "});\n";
    }
    if (lenguaje == "kotlin" || lenguaje == "kt") {
        return
            "// Script Kotlin ejecutado en la JVM/ART compartida de FunshiEngineGL.\n"
            "// Las propiedades var son editables como SerializeField en el inspector.\n"
            "class " + clase + " : ScriptFunshi() {\n"
            "    var velocidad: Float = 5.0f\n"
            "\n"
            "    override fun iniciar(objeto: Entidad) {\n"
            "        imprimir(\"Script Kotlin iniciado en ${objeto.nombre}\")\n"
            "    }\n"
            "\n"
            "    override fun actualizar(objeto: Entidad, dt: Float) {\n"
            "        val (mx, my) = Input.eje2D(\"Mover\")\n"
            "        if (mx != 0f || my != 0f) {\n"
            "            objeto.trasladar(mx * velocidad * dt, 0f, my * velocidad * dt)\n"
            "        }\n"
            "    }\n"
            "}\n";
    }
    if (lenguaje == "java") {
        return
            "// Script Java ejecutado por el motor via JNI (requiere compilar\n"
            "// el motor con -DFUNSHI_JAVA=ON). Los campos publicos son\n"
            "// SerializeField editables en el inspector.\n"
            "// El nombre de la clase debe coincidir con el del archivo.\n"
            "public class " + clase + " implements Comportamiento {\n"
            "    // public float velocidad = 5.0f;\n"
            "\n"
            "    @Override\n"
            "    public void iniciar(long objeto) {}\n"
            "\n"
            "    @Override\n"
            "    public void actualizar(long objeto, double deltaTime) {}\n"
            "\n"
            "    @Override\n"
            "    public void detener(long objeto) {}\n"
            "}\n";
    }

    // Script componente usa la convencion <ClassName>.cpp. La clase compilada
    // se llama FUNSHI_NOMBRE_CLASE: asi el mismo template compila para
    // cualquier <ClassName>.cpp del proyecto.
    return
        "#include \"Behaviour/IScriptBehaviour.h\"\n"
        "\n"
        "// Script C++ ejecutado por el motor (compilado a .so con hot\n"
        "// reload en play mode). Los campos expuestos con REFLECT_*\n"
        "// aparecen como SerializeField en el inspector.\n"
        "class FUNSHI_NOMBRE_CLASE : public IScriptBehaviour {\n"
        "public:\n"
        "    // float velocidad = 5.0f; // descomenten y agreguen aca\n"
        "\n"
        "    REFLECT_INICIO(FUNSHI_NOMBRE_CLASE)\n"
        "        // REFLECT_CAMPO(velocidad)\n"
        "    REFLECT_FIN\n"
        "\n"
        "    void onStart(GameObject* owner) override { (void)owner; }\n"
        "    void onUpdate(GameObject* owner, float deltaTime) override {\n"
        "        (void)owner; (void)deltaTime;\n"
        "    }\n"
        "    void onStop(GameObject* owner) override { (void)owner; }\n"
        "\n"
        "    std::vector<::ReflejoScripts::DefCampo>\n"
        "    camposReflejados() const override { return reflexion(); }\n"
        "};\n"
        "\n"
        "// Export requerida por el backend del motor; no renombrar.\n"
        "// En Windows/MSVC la fabrica viaja marcada con\n"
        "// FUNSHI_COMPORTAMIENTO_EXPORT: sin ese atributo la .dll compila pero\n"
        "// no exporta el simbolo y el motor no la encuentra (GetProcAddress).\n"
        "extern \"C\" FUNSHI_COMPORTAMIENTO_EXPORT IScriptBehaviour* FUNSHI_CREAR_COMPORTAMIENTO(\n"
        "    const MotorScript::ApiScriptGameObject* api) {\n"
        "    (void)api;\n"
        "    return new FUNSHI_NOMBRE_CLASE();\n"
        "}\n";
}