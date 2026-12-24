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
#include "ProjectManager.h"
#include "Proyecto/ArchivoProyecto.h"
#include "Proyecto/RegistroProyectos.h"
#include "ConfigRendimiento.h"

#include <filesystem>
#include <iostream>
#include <algorithm>

namespace {

std::error_code makeEc() { return {}; }

bool crearDirs(const std::string& path, std::error_code& ec) {
    std::filesystem::create_directories(path, ec);
    return !ec;
}

bool existeDir(const std::string& path) {
    std::error_code ec;
    return std::filesystem::is_directory(path, ec) && !ec;
}

} // namespace

void ProjectManager::migrarProyectosAntiguos() {
    migrarProyectosAntiguosEn(ProjectPaths::directorioBase(),
                              ProjectPaths::directorioProyects());
}

void ProjectManager::migrarProyectosAntiguosEn(const std::string& base,
                                               const std::string& destino) {
    std::error_code ec;

    std::filesystem::create_directories(destino, ec);

    for (const auto& entry : std::filesystem::directory_iterator(base, ec)) {
        if (!entry.is_directory(ec)) continue;
        const std::string nombre = entry.path().filename().string();
        if (ProjectPaths::esNombreValido(nombre) && !existeDir(destino + "/" + nombre)) {
            std::filesystem::rename(entry.path(), destino + "/" + nombre, ec);
        }
    }
}

void ProjectManager::migrarConfiguracionGlobal() {
    const std::string base = ProjectPaths::directorioBase();
    const std::string oldConfig = base + "/Configuracion.json";
    const std::string newConfig = ProjectPaths::rutaConfiguracionGeneral();
    std::error_code ec;

    if (std::filesystem::exists(oldConfig, ec) && !std::filesystem::exists(newConfig, ec)) {
        std::filesystem::create_directories(ProjectPaths::directorioConfiguraciones(), ec);
        std::filesystem::copy_file(oldConfig, newConfig,
                                   std::filesystem::copy_options::overwrite_existing, ec);
    }
}

bool ProjectManager::crearEstructuraProyecto(const std::string& nombre) {
    std::error_code ec;
    const std::string mem = ProjectPaths::directorioMemory(nombre);
    const std::string src = ProjectPaths::directorioSrc(nombre);
    const std::string binScene = ProjectPaths::rutaSceneDir(nombre);

    // Migracion de proyectos legacy que guardaban el descriptor y la escena
    // directamente en la raiz de FunshiEngine-DATA/Binarios (estructura anterior a
    // Proyects/).
    const std::string base = ProjectPaths::directorioBase();
    const std::string oldBBDD = base + "/Binarios/SceneBBDDObjetos.txt";
    const std::string newBBDD = ProjectPaths::directorioBinarios(nombre) + "/SceneBBDDObjetos.txt";
    if (!std::filesystem::exists(newBBDD, ec) && std::filesystem::exists(oldBBDD, ec)) {
        std::filesystem::copy_file(oldBBDD, newBBDD,
                                   std::filesystem::copy_options::overwrite_existing, ec);
        const std::string oldSceneDir = base + "/Binarios/Scene";
        if (std::filesystem::exists(oldSceneDir, ec)) {
            std::filesystem::copy(oldSceneDir, binScene,
                                  std::filesystem::copy_options::recursive |
                                  std::filesystem::copy_options::overwrite_existing, ec);
        }
    }

    // Solo la estructura que el motor usa: los datos del proyecto (Memory) y
    // la raiz de assets (src<nombre>). Las carpetas de assets del usuario
    // (sonidos, scripts, mods...) las crea el usuario, desde el explorador,
    // cuando las necesita.
    return crearDirs(mem + "/Binarios/Scene", ec) &&
           crearDirs(src, ec) &&
           crearDirs(binScene, ec);
}

void ProjectManager::asegurarEstructuraBase() {
    std::error_code ec;
    std::filesystem::create_directories(ProjectPaths::directorioProyects(), ec);
    std::filesystem::create_directories(ProjectPaths::directorioConfiguraciones(), ec);
    std::filesystem::create_directories(ProjectPaths::directorioExportaciones(), ec);
    // Carpeta global de mods del motor: el descubrimiento la recorre al
    // arrancar y el usuario deja ahi los .fmod que instala a mano.
    std::filesystem::create_directories(ProjectPaths::directorioMods(), ec);

    migrarProyectosAntiguos();
    migrarConfiguracionGlobal();

    // Sincronizar el archivo persistente proyectos.json con las carpetas
    // existentes en Proyects/ sin pisar proyectos ubicados en otras rutas.
    std::string errorRegistro;
    RegistroProyectos::sincronizarConCarpeta(ProjectPaths::directorioProyects(), errorRegistro);

    // Proyectos creados antes de que existiera el .fnep: se les genera el
    // suyo (nunca se pisa uno existente).
    for (const Proyecto& proyecto : descubrirProyectos()) {
        std::string error;
        if (proyecto.valido) ArchivoProyecto::asegurar(proyecto.nombre, error);
    }
}

std::vector<ProjectManager::Proyecto> ProjectManager::descubrirProyectos() {
    std::vector<Proyecto> lista;

    auto agregarSiNoEsta = [&lista](const std::string& nombre, const std::string& rutaDir) {
        if (!ProjectPaths::esNombreValido(nombre) || nombre[0] == '.') return;
        const std::string norm = RegistroProyectos::normalizarRuta(rutaDir);
        if (norm.empty() || !existeDir(norm)) return;
        for (const Proyecto& previa : lista) {
            if (RegistroProyectos::mismosNombres(previa.nombre, nombre)) return;
        }
        Proyecto p;
        p.nombre = nombre;
        p.ruta = norm;
        p.rutaSrc = norm + "/" + ProjectPaths::nombreRaizSrc(nombre);
        p.valido = existeDir(norm + "/Memory") && existeDir(p.rutaSrc);
        lista.push_back(std::move(p));
    };

    // 1) Proyectos registrados en <Proyects>/proyectos.json (pueden vivir en
    //    cualquier ubicacion del disco).
    for (const RegistroProyectos::Entrada& e : RegistroProyectos::leer()) {
        agregarSiNoEsta(e.nombre, e.ruta);
    }

    // 2) Respaldo/retrocompatibilidad: carpetas locales en Proyects/ que aun
    //    no esten en proyectos.json.
    const std::string proyectsDir = ProjectPaths::directorioProyects();
    std::error_code ec;
    if (std::filesystem::exists(proyectsDir, ec)) {
        for (const auto& entry : std::filesystem::directory_iterator(proyectsDir, ec)) {
            if (ec) break;
            std::error_code ecDir;
            if (!entry.is_directory(ecDir) || ecDir) continue;
            const std::string nombre = entry.path().filename().string();
            agregarSiNoEsta(nombre, entry.path().string());
        }
    }

    std::sort(lista.begin(), lista.end(), [](const Proyecto& a, const Proyecto& b) {
        return a.nombre < b.nombre;
    });
    return lista;
}

std::optional<ProjectManager::Proyecto> ProjectManager::buscarProyecto(const std::string& nombre) {
    if (!ProjectPaths::esNombreValido(nombre)) return std::nullopt;
    const std::string ruta = ProjectPaths::directorioProyecto(nombre);
    if (!existeDir(ruta)) return std::nullopt;

    Proyecto p;
    p.nombre = nombre;
    p.ruta = RegistroProyectos::normalizarRuta(ruta);
    p.rutaSrc = p.ruta + "/" + ProjectPaths::nombreRaizSrc(nombre);
    p.valido = existeDir(p.ruta + "/Memory") && existeDir(p.rutaSrc);
    return p;
}

bool ProjectManager::crearProyecto(const std::string& nombre,
                                   const std::string& ubicacionPadre) {
    if (!ProjectPaths::esNombreValido(nombre)) return false;

    std::string rutaObjetivo;
    if (!ubicacionPadre.empty()) {
        rutaObjetivo = ProjectPaths::directorioProyectoEn(ubicacionPadre, nombre);
        std::string errorReg;
        if (!RegistroProyectos::registrar(nombre, rutaObjetivo, errorReg)) return false;
    } else {
        rutaObjetivo = ProjectPaths::directorioProyecto(nombre);
    }

    // Si el proyecto ya existe, se completa la estructura que le falta.
    if (!crearEstructuraProyecto(nombre)) return false;

    std::string errorReg;
    RegistroProyectos::registrar(nombre, rutaObjetivo, errorReg);

    std::string error;
    return ArchivoProyecto::asegurar(nombre, error);
}

bool ProjectManager::crearProyectoNuevo(const std::string& nombre,
                                        std::error_code& error,
                                        const std::string& ubicacionPadre) {
    namespace fs = std::filesystem;
    error.clear();
    if (!ProjectPaths::esNombreValido(nombre) || nombre == "." || nombre == "..") {
        error = std::make_error_code(std::errc::invalid_argument);
        return false;
    }

    // Si ya hay un proyecto existente registrado con ese nombre, no se pisa.
    if (auto existente = RegistroProyectos::buscarRuta(nombre);
        existente && existeDir(*existente)) {
        error = std::make_error_code(std::errc::file_exists);
        return false;
    }

    const fs::path raiz(ubicacionPadre.empty()
                            ? ProjectPaths::directorioProyects()
                            : RegistroProyectos::normalizarRuta(ubicacionPadre));
    if (raiz.empty()) {
        error = std::make_error_code(std::errc::invalid_argument);
        return false;
    }
    const fs::path proyecto = raiz / nombre;
    fs::create_directories(raiz, error);
    if (error) return false;

    // create_directory reserva el nombre de forma atomica: no entra a reparar ni
    // migrar el contenido si otro proyecto ya ocupa esa ruta.
    const bool reservado = fs::create_directory(proyecto, error);
    if (error || !reservado) {
        if (!error) error = std::make_error_code(std::errc::file_exists);
        return false;
    }

    // El motor solo crea sus dos carpetas: los datos del proyecto (Memory) y
    // la raiz de assets (src<nombre>). Las carpetas de assets del usuario
    // (sonidos, scripts, mods...) las crea el usuario cuando las necesita.
    const std::vector<fs::path> directorios = {
        proyecto / "Memory" / "Binarios" / "Scene",
        proyecto / ProjectPaths::nombreRaizSrc(nombre)};
    std::vector<fs::path> creados;
    auto revertir = [&creados, &proyecto]() {
        for (auto it = creados.rbegin(); it != creados.rend(); ++it) {
            std::error_code ignorado;
            fs::remove(*it, ignorado);
        }
        std::error_code ignorado;
        fs::remove(proyecto, ignorado);
    };
    for (const fs::path& directorio : directorios) {
        error.clear();
        if (!fs::create_directories(directorio, error) && error) {
            revertir();
            return false;
        }
        fs::path actual = directorio;
        while (actual != proyecto && actual.has_relative_path()) {
            creados.push_back(actual);
            actual = actual.parent_path();
        }
    }

    std::string errorRegistro;
    if (!RegistroProyectos::registrar(nombre, proyecto.string(), errorRegistro)) {
        revertir();
        error = std::make_error_code(std::errc::io_error);
        return false;
    }

    std::string errorFnep;
    if (!ArchivoProyecto::asegurar(nombre, errorFnep)) {
        std::string ignoradoErr;
        RegistroProyectos::eliminar(nombre, ignoradoErr);
        revertir();
        error = std::make_error_code(std::errc::io_error);
        return false;
    }

    // Un proyecto nuevo arranca con el descarte de caras traseras (ahorra casi
    // la mitad de los triangulos), el orden de dibujo, los niveles de detalle
    // automaticos, el recorte por pedazos de las mallas grandes y los cascos
    // de MallaCollider simplificados. Los proyectos
    // existentes no tienen este archivo y quedan con los valores por defecto
    // (apagados): se ven y se mueven igual que antes. Si no se puede escribir,
    // el proyecto sirve igual.
    ConfigRendimiento rendimiento;
    rendimiento.dibujado.descarteCarasTraseras = true;
    rendimiento.calidad.lodAutomatico = true;
    rendimiento.dibujado.ordenarObjetos = true;
    rendimiento.dibujado.clusteres = true;
    rendimiento.fisica.cascoSimplificado = true;
    std::string errorRendimiento;
    if (!rendimiento.guardar(
            (proyecto / "Memory" / ConfigRendimiento::kNombreArchivo).string(),
            &errorRendimiento)) {
        std::cerr << "[Proyecto] " << errorRendimiento << '\n';
    }
    return true;
}

bool ProjectManager::renombrarProyecto(const std::string& viejo, const std::string& nuevo) {
    if (!ProjectPaths::esNombreValido(viejo) || !ProjectPaths::esNombreValido(nuevo) || viejo == nuevo)
        return false;

    const std::string rutaViejo = ProjectPaths::directorioProyecto(viejo);
    if (!existeDir(rutaViejo)) return false;

    // Si ya existe otro proyecto registrado con el nombre destino, no colisionar.
    if (auto existenteNuevo = RegistroProyectos::buscarRuta(nuevo);
        existenteNuevo && existeDir(*existenteNuevo)) {
        return false;
    }

    // Renombrar en la misma ubicacion padre donde vive el proyecto.
    const std::filesystem::path padre = std::filesystem::path(rutaViejo).parent_path();
    const std::string rutaNuevo = (padre / nuevo).string();
    if (existeDir(rutaNuevo)) return false;

    std::error_code ec;
    std::filesystem::rename(rutaViejo, rutaNuevo, ec);
    if (ec) return false;

    // Renombrar src<viejo> -> src<nuevo> dentro del proyecto movido
    const std::string srcViejo = rutaNuevo + "/" + ProjectPaths::nombreRaizSrc(viejo);
    const std::string srcNuevo = rutaNuevo + "/" + ProjectPaths::nombreRaizSrc(nuevo);
    ec.clear();
    if (std::filesystem::is_directory(srcViejo, ec) && !ec) {
        ec.clear();
        std::filesystem::rename(srcViejo, srcNuevo, ec);
        if (ec) return false;
    }
    // Actualizar proyectos.json ANTES de asegurar el .fnep para que rutaDe(nuevo)
    // apunte a la nueva carpeta.
    std::string errorReg;
    if (!RegistroProyectos::renombrar(viejo, nuevo, rutaNuevo, errorReg)) return false;

    // El .fnep lleva el nombre del proyecto: se reescribe con el nuevo.
    ec.clear();
    std::filesystem::remove(rutaNuevo + "/" + viejo + ".fnep", ec);
    std::string error;
    return ArchivoProyecto::asegurar(nuevo, error);
}

bool ProjectManager::eliminarProyecto(const std::string& nombre) {
    if (!ProjectPaths::esNombreValido(nombre)) return false;
    const std::string ruta = ProjectPaths::directorioProyecto(nombre);
    if (!existeDir(ruta)) return false;

    std::error_code ec;
    std::filesystem::remove_all(ruta, ec);
    if (ec) return false;

    std::string errorReg;
    RegistroProyectos::eliminar(nombre, errorReg);
    return true;
}

bool ProjectManager::desvincularProyecto(const std::string& nombre) {
    if (!ProjectPaths::esNombreValido(nombre)) return false;
    std::string errorReg;
    return RegistroProyectos::eliminar(nombre, errorReg);
}
