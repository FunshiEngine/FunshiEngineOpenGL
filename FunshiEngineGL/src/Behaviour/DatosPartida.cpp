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
#include "DatosPartida.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <system_error>

namespace fs = std::filesystem;

namespace {
void fallo(std::string* error, const std::string& motivo) {
    if (error) *error = motivo;
    std::cerr << "[partida] " << motivo << '\n';
}
}  // namespace

bool DatosPartida::claveValida(const std::string& clave) {
    return !clave.empty() && clave.size() <= kMaxClave;
}

DatosPartida::Tipo DatosPartida::tipoDe(const nlohmann::json& valor) {
    if (valor.is_number()) return Tipo::Numero;
    if (valor.is_string()) return Tipo::Texto;
    if (valor.is_boolean()) return Tipo::Logico;
    return Tipo::Json;
}

bool DatosPartida::fijar(const std::string& clave, nlohmann::json valor) {
    if (!claveValida(clave)) {
        std::cerr << "[partida] la clave tiene que tener entre 1 y " << kMaxClave
                  << " letras\n";
        return false;
    }
    const auto it = valores_.find(clave);
    if (it == valores_.end() && valores_.size() >= kMaxClaves) {
        std::cerr << "[partida] no entran mas de " << kMaxClaves << " claves\n";
        return false;
    }
    if (it != valores_.end()) {
        if (it->second == valor) return true;
        it->second = std::move(valor);
    } else {
        valores_.emplace(clave, std::move(valor));
    }
    notificarCambio(clave);
    return true;
}

bool DatosPartida::fijarNumero(const std::string& clave, double valor) {
    return fijar(clave, nlohmann::json(valor));
}

bool DatosPartida::fijarTexto(const std::string& clave, const std::string& valor) {
    if (valor.size() > kMaxTexto) {
        std::cerr << "[partida] el texto de '" << clave << "' es demasiado largo\n";
        return false;
    }
    return fijar(clave, nlohmann::json(valor));
}

bool DatosPartida::fijarLogico(const std::string& clave, bool valor) {
    return fijar(clave, nlohmann::json(valor));
}

bool DatosPartida::fijarJson(const std::string& clave, const std::string& valorJson) {
    if (valorJson.size() > kMaxTexto) {
        std::cerr << "[partida] el JSON de '" << clave << "' es demasiado largo\n";
        return false;
    }
    nlohmann::json valor = nlohmann::json::parse(valorJson, nullptr, false);
    if (valor.is_discarded()) {
        std::cerr << "[partida] el valor de '" << clave << "' no es JSON valido\n";
        return false;
    }
    return fijar(clave, std::move(valor));
}

DatosPartida::Tipo DatosPartida::tipo(const std::string& clave) const {
    const auto it = valores_.find(clave);
    return it == valores_.end() ? Tipo::Ninguno : tipoDe(it->second);
}

bool DatosPartida::existe(const std::string& clave) const {
    return valores_.count(clave) != 0;
}

double DatosPartida::numero(const std::string& clave, double porDefecto) const {
    const auto it = valores_.find(clave);
    if (it == valores_.end() || !it->second.is_number()) return porDefecto;
    return it->second.get<double>();
}

std::string DatosPartida::texto(const std::string& clave, const std::string& porDefecto) const {
    const auto it = valores_.find(clave);
    if (it == valores_.end() || !it->second.is_string()) return porDefecto;
    return it->second.get<std::string>();
}

bool DatosPartida::logico(const std::string& clave, bool porDefecto) const {
    const auto it = valores_.find(clave);
    if (it == valores_.end() || !it->second.is_boolean()) return porDefecto;
    return it->second.get<bool>();
}

std::string DatosPartida::json(const std::string& clave) const {
    const auto it = valores_.find(clave);
    if (it == valores_.end()) return {};
    return it->second.dump(-1, ' ', false, nlohmann::json::error_handler_t::replace);
}

bool DatosPartida::borrar(const std::string& clave) {
    if (valores_.erase(clave) == 0) return false;
    notificarCambio(clave);
    return true;
}

void DatosPartida::limpiar() { valores_.clear(); }

std::uint64_t DatosPartida::suscribirCambio(const void* dueno,
                                            const std::string& patron,
                                            bool esPrefijo, CallbackCambio cb,
                                            std::function<void()> liberar) {
    if (!cb || (!esPrefijo && !claveValida(patron)) ||
        (esPrefijo && patron.size() > kMaxClave)) {
        if (liberar) liberar();
        return 0;
    }
    auto s = std::make_shared<SuscripcionCambio>();
    s->id = proximoIdOyente_++;
    s->dueno = dueno;
    s->patron = patron;
    s->esPrefijo = esPrefijo;
    s->callback = std::move(cb);
    s->liberar = std::move(liberar);
    oyentes_.push_back(s);
    return s->id;
}

bool DatosPartida::desuscribirCambio(std::uint64_t id) {
    if (id == 0) return false;
    for (auto it = oyentes_.begin(); it != oyentes_.end(); ++it) {
        if ((*it)->id == id && (*it)->activa) {
            auto s = *it;
            s->activa = false;
            if (!s->enUso) {
                oyentes_.erase(it);
                s->liberarSeguro();
            }
            return true;
        }
    }
    return false;
}

void DatosPartida::quitarOyentesDe(const void* dueno) {
    std::vector<std::shared_ptr<SuscripcionCambio>> aLiberar;
    oyentes_.erase(
        std::remove_if(oyentes_.begin(), oyentes_.end(),
                       [&](const std::shared_ptr<SuscripcionCambio>& s) {
                           if (!s) return true;
                           if (dueno == nullptr || s->dueno == dueno) {
                               s->activa = false;
                               if (!s->enUso) {
                                   aLiberar.push_back(s);
                                   return true;
                               }
                           }
                           return false;
                       }),
        oyentes_.end());
    for (auto& s : aLiberar) s->liberarSeguro();
}

void DatosPartida::notificarCambio(const std::string& clave) {
    constexpr int kMaxProfundidadCambio = 16;
    if (oyentes_.empty() || profundidadEmision_ >= kMaxProfundidadCambio) return;
    ++profundidadEmision_;
    const auto snapshot = oyentes_;
    for (const auto& s : snapshot) {
        if (!s || !s->activa || !s->callback) continue;
        const bool coincide =
            s->esPrefijo
                ? (clave.size() >= s->patron.size() &&
                   clave.compare(0, s->patron.size(), s->patron) == 0)
                : (clave == s->patron);
        if (!coincide) continue;
        s->enUso = true;
        try {
            s->callback(clave);
        } catch (const std::exception& e) {
            std::cerr << "[partida] excepcion en oyente de '" << clave
                      << "': " << e.what() << '\n';
        } catch (...) {
            std::cerr << "[partida] excepcion desconocida en oyente de '"
                      << clave << "'\n";
        }
        s->enUso = false;
        if (!s->activa) {
            s->liberarSeguro();
        }
    }
    --profundidadEmision_;
    if (profundidadEmision_ == 0) {
        oyentes_.erase(
            std::remove_if(oyentes_.begin(), oyentes_.end(),
                           [](const std::shared_ptr<SuscripcionCambio>& s) {
                               return !s || !s->activa;
                           }),
            oyentes_.end());
    }
}

std::vector<std::string> DatosPartida::claves() const {
    std::vector<std::string> salida;
    salida.reserve(valores_.size());
    for (const auto& par : valores_) salida.push_back(par.first);
    return salida;
}

std::string DatosPartida::serializarJson() const {
    return serializarJsonPorPrefijo({});
}

std::string DatosPartida::serializarJsonPorPrefijo(
    const std::string& prefijo) const {
    nlohmann::json todo = nlohmann::json::object();
    for (const auto& par : valores_) {
        if (!prefijo.empty() &&
            (par.first.size() < prefijo.size() ||
             par.first.compare(0, prefijo.size(), prefijo) != 0)) {
            continue;
        }
        todo[par.first] = par.second;
    }
    return todo.dump(2, ' ', false, nlohmann::json::error_handler_t::replace);
}

bool DatosPartida::escribirTextoAtomico(const std::string& ruta,
                                        const std::string& texto,
                                        std::string* error) {
    if (ruta.empty()) {
        fallo(error, "falta la ruta del archivo");
        return false;
    }
    std::error_code ec;
    const fs::path destino = fs::u8path(ruta);
    if (destino.has_parent_path()) fs::create_directories(destino.parent_path(), ec);
    fs::path temporal = destino;
    temporal += ".tmp";
    {
        std::ofstream salida(temporal, std::ios::binary | std::ios::trunc);
        if (!salida) {
            fallo(error, "no se pudo escribir '" + ruta + "'");
            return false;
        }
        salida.write(texto.data(), static_cast<std::streamsize>(texto.size()));
        salida.flush();
        if (!salida) {
            salida.close();
            fs::remove(temporal, ec);
            fallo(error, "no se pudo escribir '" + ruta + "'");
            return false;
        }
    }
    fs::rename(temporal, destino, ec);
    if (ec) {
        // Windows no reemplaza con rename si el destino existe.
        std::error_code ec2;
        fs::remove(destino, ec2);
        ec.clear();
        fs::rename(temporal, destino, ec);
    }
    if (ec) {
        fs::remove(temporal, ec);
        fallo(error, "no se pudo reemplazar '" + ruta + "'");
        return false;
    }
    return true;
}

bool DatosPartida::guardar(const std::string& ruta, std::string* error) const {
    if (ruta.empty()) {
        fallo(error, "falta la ruta del archivo");
        return false;
    }
    return escribirTextoAtomico(ruta, serializarJson(), error);
}

bool DatosPartida::cargar(const std::string& ruta, std::string* error) {
    return cargar(ruta, false, error);
}

bool DatosPartida::cargar(const std::string& ruta, bool mezclar,
                          std::string* error) {
    std::error_code ec;
    const fs::path origen = fs::u8path(ruta);
    if (ruta.empty() || !fs::is_regular_file(origen, ec)) {
        fallo(error, "no existe el archivo '" + ruta + "'");
        return false;
    }
    const auto tam = fs::file_size(origen, ec);
    if (ec || tam > kMaxArchivo) {
        fallo(error, "el archivo '" + ruta + "' es demasiado grande");
        return false;
    }
    std::ifstream entrada(origen, std::ios::binary);
    std::ostringstream buffer;
    buffer << entrada.rdbuf();
    nlohmann::json todo = nlohmann::json::parse(buffer.str(), nullptr, false);
    if (todo.is_discarded() || !todo.is_object()) {
        fallo(error, "el archivo '" + ruta + "' no tiene datos de partida validos");
        return false;
    }
    if (todo.size() > kMaxClaves) {
        fallo(error, "el archivo '" + ruta + "' tiene demasiadas claves");
        return false;
    }
    std::map<std::string, nlohmann::json> nuevos;
    for (auto it = todo.begin(); it != todo.end(); ++it) {
        if (!claveValida(it.key())) {
            fallo(error, "el archivo '" + ruta + "' tiene una clave invalida");
            return false;
        }
        nuevos.emplace(it.key(), it.value());
    }
    std::vector<std::string> modificadas;
    if (mezclar) {
        std::size_t nuevasSinExistir = 0;
        for (const auto& par : nuevos) {
            if (valores_.find(par.first) == valores_.end()) ++nuevasSinExistir;
        }
        if (valores_.size() + nuevasSinExistir > kMaxClaves) {
            fallo(error, "la mezcla excede el limite de claves");
            return false;
        }
        for (auto& par : nuevos) {
            auto it = valores_.find(par.first);
            if (it == valores_.end()) {
                modificadas.push_back(par.first);
                valores_.emplace(par.first, std::move(par.second));
            } else if (it->second != par.second) {
                modificadas.push_back(par.first);
                it->second = std::move(par.second);
            }
        }
    } else {
        for (const auto& par : valores_) {
            if (nuevos.find(par.first) == nuevos.end()) {
                modificadas.push_back(par.first);
            }
        }
        for (const auto& par : nuevos) {
            auto it = valores_.find(par.first);
            if (it == valores_.end() || it->second != par.second) {
                modificadas.push_back(par.first);
            }
        }
        valores_ = std::move(nuevos);
    }
    for (const std::string& clave : modificadas) {
        notificarCambio(clave);
    }
    return true;
}

DatosPartida& DatosPartida::global() {
    static DatosPartida datos;
    return datos;
}
