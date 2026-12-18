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
#include "RegistroProyectos.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <sstream>
#include <system_error>

#include <nlohmann/json.hpp>

#include "../ProjectPaths.h"

namespace fs = std::filesystem;

namespace RegistroProyectos {

namespace {

constexpr const char* kFormato = "funshi-proyectos";

struct CacheArchivo {
    std::string rutaArchivo;
    bool existia = false;
    fs::file_time_type mtime{};
    std::uintmax_t tamano = 0;
    std::vector<Entrada> entradas;
    bool valida = false;
};

std::mutex& mutexCache() {
    static std::mutex m;
    return m;
}

CacheArchivo& cache() {
    static CacheArchivo c;
    return c;
}

std::string resolverRutaArchivo(const std::string& rutaArchivo) {
    return rutaArchivo.empty() ? rutaPorDefecto() : rutaArchivo;
}

std::string quitarBarraFinal(std::string s) {
    while (s.size() > 1 && (s.back() == '/' || s.back() == '\\')) {
#ifdef _WIN32
        if (s.size() == 3 && s[1] == ':') break;
#endif
        s.pop_back();
    }
    return s;
}

std::vector<Entrada> parsearDesdeDisco(const std::string& ruta) {
    std::vector<Entrada> resultado;
    std::error_code ec;
    if (!fs::is_regular_file(ruta, ec) || ec) return resultado;

    std::ifstream entrada(ruta, std::ios::binary);
    if (!entrada) return resultado;
    std::stringstream ss;
    ss << entrada.rdbuf();

    const nlohmann::json j = nlohmann::json::parse(ss.str(), nullptr, false);
    if (j.is_discarded() || !j.is_object()) return resultado;

    const std::string formato = j.value("formato", std::string());
    if (!formato.empty() && formato != kFormato) return resultado;

    const int version = j.value("version", kVersionFormato);
    if (version < 1 || version > kVersionFormato) return resultado;

    if (!j.contains("proyectos") || !j["proyectos"].is_array()) return resultado;

    for (const auto& item : j["proyectos"]) {
        if (!item.is_object()) continue;
        const std::string nombre = item.value("nombre", std::string());
        const std::string dir = item.value("ruta", std::string());
        if (nombre.empty() || dir.empty() || !ProjectPaths::esNombreValido(nombre)) continue;

        Entrada e;
        e.nombre = nombre;
        e.ruta = normalizarRuta(dir);
        if (item.contains("ultimoAcceso") && item["ultimoAcceso"].is_number_integer()) {
            const std::int64_t ts = item["ultimoAcceso"].get<std::int64_t>();
            e.ultimoAcceso = ts > 0 ? ts : 0;
        }

        bool duplicado = false;
        for (Entrada& previa : resultado) {
            if (mismosNombres(previa.nombre, e.nombre)) {
                previa.ruta = e.ruta;
                previa.ultimoAcceso = std::max(previa.ultimoAcceso, e.ultimoAcceso);
                duplicado = true;
                break;
            }
        }
        if (!duplicado) resultado.push_back(std::move(e));
    }

    std::sort(resultado.begin(), resultado.end(), [](const Entrada& a, const Entrada& b) {
        return a.nombre < b.nombre;
    });
    return resultado;
}

std::vector<Entrada> leerConCache(const std::string& rutaArchivo) {
    const std::string ruta = resolverRutaArchivo(rutaArchivo);
    std::error_code ec;
    const bool existe = fs::is_regular_file(ruta, ec) && !ec;
    fs::file_time_type mtime{};
    std::uintmax_t tamano = 0;
    if (existe) {
        mtime = fs::last_write_time(ruta, ec);
        if (ec) {
            ec.clear();
            mtime = {};
        }
        tamano = fs::file_size(ruta, ec);
        if (ec) {
            ec.clear();
            tamano = 0;
        }
    }

    std::lock_guard<std::mutex> lock(mutexCache());
    CacheArchivo& c = cache();
    if (c.valida && c.rutaArchivo == ruta && c.existia == existe &&
        (!existe || (c.mtime == mtime && c.tamano == tamano))) {
        return c.entradas;
    }

    std::vector<Entrada> entradas = existe ? parsearDesdeDisco(ruta) : std::vector<Entrada>{};
    c.rutaArchivo = ruta;
    c.existia = existe;
    c.mtime = mtime;
    c.tamano = tamano;
    c.entradas = entradas;
    c.valida = true;
    return entradas;
}

}  // namespace

std::string rutaPorDefecto() {
    return ProjectPaths::rutaRegistroProyectos();
}

std::string normalizarRuta(const std::string& ruta) {
    if (ruta.empty()) return std::string();
    std::error_code ec;
    fs::path p(ruta);
    fs::path res = fs::weakly_canonical(p, ec);
    if (ec) {
        ec.clear();
        if (!p.is_absolute()) p = fs::absolute(p, ec);
        res = p.lexically_normal();
    }
    return quitarBarraFinal(res.string());
}

bool mismosNombres(const std::string& a, const std::string& b) {
#ifdef _WIN32
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (std::tolower(static_cast<unsigned char>(a[i])) !=
            std::tolower(static_cast<unsigned char>(b[i])))
            return false;
    }
    return true;
#else
    return a == b;
#endif
}

bool mismasRutas(const std::string& a, const std::string& b) {
    const std::string na = normalizarRuta(a);
    const std::string nb = normalizarRuta(b);
    if (na.empty() || nb.empty()) return false;
#ifdef _WIN32
    return mismosNombres(na, nb);
#else
    return na == nb;
#endif
}

std::vector<Entrada> leer(const std::string& rutaArchivo) {
    return leerConCache(rutaArchivo);
}

bool guardar(const std::vector<Entrada>& entradasIn, std::string& error,
             const std::string& rutaArchivo) {
    error.clear();
    const std::string ruta = resolverRutaArchivo(rutaArchivo);

    std::vector<Entrada> entradas;
    entradas.reserve(entradasIn.size());
    for (const Entrada& e : entradasIn) {
        if (e.nombre.empty() || e.ruta.empty() || !ProjectPaths::esNombreValido(e.nombre))
            continue;
        Entrada limpia{e.nombre, normalizarRuta(e.ruta), e.ultimoAcceso > 0 ? e.ultimoAcceso : 0};
        bool reemplazada = false;
        for (Entrada& previa : entradas) {
            if (mismosNombres(previa.nombre, limpia.nombre)) {
                previa = limpia;
                reemplazada = true;
                break;
            }
        }
        if (!reemplazada) entradas.push_back(std::move(limpia));
    }
    std::sort(entradas.begin(), entradas.end(), [](const Entrada& a, const Entrada& b) {
        return a.nombre < b.nombre;
    });

    nlohmann::json lista = nlohmann::json::array();
    for (const Entrada& e : entradas) {
        nlohmann::json item = {{"nombre", e.nombre}, {"ruta", e.ruta}};
        if (e.ultimoAcceso > 0) item["ultimoAcceso"] = e.ultimoAcceso;
        lista.push_back(std::move(item));
    }
    nlohmann::json j = {
        {"formato", kFormato},
        {"version", kVersionFormato},
        {"proyectos", std::move(lista)},
    };

    const fs::path destino(ruta);
    std::error_code ec;
    if (destino.has_parent_path()) {
        fs::create_directories(destino.parent_path(), ec);
        if (ec) {
            error = "No se pudo crear la carpeta del registro: " +
                    destino.parent_path().string();
            return false;
        }
    }

    const fs::path temporal = destino.string() + ".tmp";
    {
        std::ofstream salida(temporal, std::ios::binary | std::ios::trunc);
        if (!salida) {
            error = "No se pudo escribir " + temporal.string();
            return false;
        }
        salida << j.dump(2) << '\n';
        if (!salida) {
            error = "Fallo la escritura de " + temporal.string();
            return false;
        }
    }

    ec.clear();
    fs::rename(temporal, destino, ec);
    if (ec) {
        std::error_code ignorado;
        fs::remove(temporal, ignorado);
        error = "No se pudo reemplazar " + destino.string();
        return false;
    }

    // Actualizar cache de inmediato para evitar lecturas obsoletas dentro del
    // mismo tick del reloj del filesystem.
    fs::file_time_type mtime{};
    std::uintmax_t tamano = 0;
    ec.clear();
    mtime = fs::last_write_time(destino, ec);
    if (ec) mtime = {};
    ec.clear();
    tamano = fs::file_size(destino, ec);
    if (ec) tamano = 0;

    std::lock_guard<std::mutex> lock(mutexCache());
    CacheArchivo& c = cache();
    c.rutaArchivo = ruta;
    c.existia = true;
    c.mtime = mtime;
    c.tamano = tamano;
    c.entradas = std::move(entradas);
    c.valida = true;
    return true;
}

std::optional<std::string> buscarRuta(const std::string& nombre,
                                      const std::string& rutaArchivo) {
    if (nombre.empty()) return std::nullopt;
    const std::vector<Entrada> entradas = leerConCache(rutaArchivo);
    for (const Entrada& e : entradas) {
        if (mismosNombres(e.nombre, nombre)) return e.ruta;
    }
    return std::nullopt;
}

std::optional<Entrada> buscarPorRuta(const std::string& rutaCarpeta,
                                     const std::string& rutaArchivo) {
    if (rutaCarpeta.empty()) return std::nullopt;
    const std::vector<Entrada> entradas = leerConCache(rutaArchivo);
    for (const Entrada& e : entradas) {
        if (mismasRutas(e.ruta, rutaCarpeta)) return e;
    }
    return std::nullopt;
}

bool registrar(const std::string& nombre, const std::string& rutaCarpeta,
               std::string& error, const std::string& rutaArchivo) {
    if (nombre.empty() || !ProjectPaths::esNombreValido(nombre) || rutaCarpeta.empty()) {
        error = "Nombre o ruta de proyecto invalida";
        return false;
    }
    std::vector<Entrada> entradas = leerConCache(rutaArchivo);
    const std::string norm = normalizarRuta(rutaCarpeta);
    bool actualizado = false;
    bool sinCambios = false;
    for (Entrada& e : entradas) {
        if (mismosNombres(e.nombre, nombre)) {
            if (e.nombre == nombre && e.ruta == norm) {
                sinCambios = true;
            } else {
                e.nombre = nombre;
                e.ruta = norm;
            }
            actualizado = true;
            break;
        }
    }
    if (sinCambios) {
        std::error_code ec;
        if (fs::is_regular_file(resolverRutaArchivo(rutaArchivo), ec) && !ec) {
            error.clear();
            return true;
        }
    }
    if (!actualizado) {
        entradas.push_back(Entrada{nombre, norm});
    }
    return guardar(entradas, error, rutaArchivo);
}

bool eliminar(const std::string& nombre, std::string& error,
              const std::string& rutaArchivo) {
    if (nombre.empty()) {
        error.clear();
        return true;
    }
    std::vector<Entrada> entradas = leerConCache(rutaArchivo);
    const auto antes = entradas.size();
    entradas.erase(
        std::remove_if(entradas.begin(), entradas.end(),
                       [&nombre](const Entrada& e) {
                           return mismosNombres(e.nombre, nombre);
                       }),
        entradas.end());
    if (entradas.size() == antes) {
        error.clear();
        return true;
    }
    return guardar(entradas, error, rutaArchivo);
}

bool renombrar(const std::string& viejo, const std::string& nuevo,
               const std::string& rutaNueva, std::string& error,
               const std::string& rutaArchivo) {
    if (viejo.empty() || nuevo.empty() || !ProjectPaths::esNombreValido(nuevo) ||
        rutaNueva.empty()) {
        error = "Parametros invalidos para renombrar proyecto en el registro";
        return false;
    }
    std::vector<Entrada> entradas = leerConCache(rutaArchivo);
    const std::string norm = normalizarRuta(rutaNueva);
    bool encontrado = false;
    for (Entrada& e : entradas) {
        if (mismosNombres(e.nombre, viejo)) {
            e.nombre = nuevo;
            e.ruta = norm;
            encontrado = true;
            break;
        }
    }
    if (!encontrado) {
        entradas.push_back(Entrada{nuevo, norm});
    }
    return guardar(entradas, error, rutaArchivo);
}

bool sincronizarConCarpeta(const std::string& raizProyects, std::string& error,
                           const std::string& rutaArchivo) {
    const std::string ruta = resolverRutaArchivo(rutaArchivo);
    std::vector<Entrada> entradas = leerConCache(ruta);
    std::error_code ec;
    const bool existiaArchivo = fs::is_regular_file(ruta, ec) && !ec;
    bool cambio = !existiaArchivo;

    ec.clear();
    if (fs::is_directory(raizProyects, ec) && !ec) {
        for (fs::directory_iterator it(raizProyects, ec), fin; !ec && it != fin;
             it.increment(ec)) {
            std::error_code ecDir;
            if (!it->is_directory(ecDir) || ecDir) continue;
            const std::string nombre = it->path().filename().string();
            if (nombre.empty() || nombre[0] == '.' || !ProjectPaths::esNombreValido(nombre))
                continue;
            bool yaEsta = false;
            for (const Entrada& e : entradas) {
                if (mismosNombres(e.nombre, nombre)) {
                    yaEsta = true;
                    break;
                }
            }
            if (!yaEsta) {
                entradas.push_back(Entrada{nombre, normalizarRuta(it->path().string())});
                cambio = true;
            }
        }
    }

    if (!cambio) {
        error.clear();
        return true;
    }
    return guardar(entradas, error, ruta);
}

bool marcarAcceso(const std::string& nombre, std::string& error,
                  const std::string& rutaArchivo) {
    if (nombre.empty() || !ProjectPaths::esNombreValido(nombre)) {
        error = "Nombre de proyecto invalido";
        return false;
    }
    std::vector<Entrada> entradas = leerConCache(rutaArchivo);
    const std::int64_t ahora = std::chrono::duration_cast<std::chrono::milliseconds>(
                                   std::chrono::system_clock::now().time_since_epoch())
                                   .count();
    std::int64_t maxAcceso = 0;
    for (const Entrada& e : entradas) {
        if (e.ultimoAcceso > maxAcceso) maxAcceso = e.ultimoAcceso;
    }
    const std::int64_t nuevoAcceso = std::max<std::int64_t>(ahora, maxAcceso + 1);

    bool encontrado = false;
    for (Entrada& e : entradas) {
        if (mismosNombres(e.nombre, nombre)) {
            e.ultimoAcceso = nuevoAcceso;
            encontrado = true;
            break;
        }
    }
    if (!encontrado) {
        if (!rutaArchivo.empty()) {
            error = "Proyecto no encontrado en el registro";
            return false;
        }
        const std::string dir = ProjectPaths::directorioProyecto(nombre);
        std::error_code ec;
        if (!fs::is_directory(dir, ec) || ec) {
            error = "Proyecto no encontrado en disco";
            return false;
        }
        entradas.push_back(Entrada{nombre, normalizarRuta(dir), nuevoAcceso});
    }
    return guardar(entradas, error, rutaArchivo);
}

std::vector<std::string> recientes(std::size_t limite, const std::string& priorizado,
                                   const std::string& rutaArchivo) {
    std::vector<std::string> resultado;
    if (limite == 0) return resultado;

    const std::vector<Entrada> entradas = leerConCache(rutaArchivo);
    std::string nombrePriorizado;
    if (!priorizado.empty()) {
        for (const Entrada& e : entradas) {
            if (mismosNombres(e.nombre, priorizado)) {
                nombrePriorizado = e.nombre;
                break;
            }
        }
    }

    std::vector<const Entrada*> abiertos;
    abiertos.reserve(entradas.size());
    for (const Entrada& e : entradas) {
        if (e.ultimoAcceso <= 0) continue;
        if (!nombrePriorizado.empty() && mismosNombres(e.nombre, nombrePriorizado)) continue;
        abiertos.push_back(&e);
    }
    std::sort(abiertos.begin(), abiertos.end(), [](const Entrada* a, const Entrada* b) {
        if (a->ultimoAcceso != b->ultimoAcceso) return a->ultimoAcceso > b->ultimoAcceso;
        return a->nombre < b->nombre;
    });

    resultado.reserve(limite);
    if (!nombrePriorizado.empty()) {
        resultado.push_back(nombrePriorizado);
    }
    for (const Entrada* e : abiertos) {
        if (resultado.size() >= limite) break;
        resultado.push_back(e->nombre);
    }
    return resultado;
}

void invalidarCache() {
    std::lock_guard<std::mutex> lock(mutexCache());
    cache() = CacheArchivo{};
}

}  // namespace RegistroProyectos
