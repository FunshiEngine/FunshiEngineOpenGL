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
#include "PuenteControlEditor.h"

#include <miniz/miniz.h>
#include <nlohmann/json.hpp>

#include <filesystem>
#include <fstream>
#include <system_error>

#ifdef _WIN32
#include <process.h>
#else
#include <unistd.h>
#endif

namespace fs = std::filesystem;

namespace ControlEditor {

namespace {

constexpr int kPedidosPorCuadro = 64;

long idProceso() {
#ifdef _WIN32
    return static_cast<long>(_getpid());
#else
    return static_cast<long>(getpid());
#endif
}

// Escritura atomica (temporal + renombrar) con permisos solo del usuario: el
// archivo lleva el token del canal.
bool escribirRegistro(const std::string& archivo, const nlohmann::json& j, std::string& error) {
    std::error_code ec;
    const fs::path destino(archivo);
    if (destino.has_parent_path()) fs::create_directories(destino.parent_path(), ec);
    if (ec) {
        error = "no se pudo crear la carpeta del registro: " + ec.message();
        return false;
    }
    const fs::path temporal(archivo + ".tmp");
    {
        std::ofstream salida(temporal, std::ios::binary | std::ios::trunc);
        if (!salida) {
            error = "no se pudo escribir " + temporal.string();
            return false;
        }
    }
    fs::permissions(temporal, fs::perms::owner_read | fs::perms::owner_write,
                    fs::perm_options::replace, ec);
    {
        std::ofstream salida(temporal, std::ios::binary | std::ios::trunc);
        salida << j.dump(2) << '\n';
        if (!salida) {
            error = "no se pudo escribir " + temporal.string();
            return false;
        }
    }
    fs::rename(temporal, destino, ec);
    if (ec) {
        fs::remove(destino, ec);
        ec.clear();
        fs::rename(temporal, destino, ec);
    }
    if (ec) {
        error = "no se pudo publicar " + archivo + ": " + ec.message();
        fs::remove(temporal, ec);
        return false;
    }
    return true;
}

}  // namespace

PuenteControlEditor::PuenteControlEditor(AccionesControlEditor& acciones)
    : acciones_(acciones), buffer_(static_cast<std::size_t>(kTamanoMaximoMensaje) + 1) {}

PuenteControlEditor::~PuenteControlEditor() { cerrar(); }

bool PuenteControlEditor::abrir(const std::string& archivoRegistro,
                                const std::string& versionMotor, std::string& error) {
    cerrar();
    error.clear();
    if (archivoRegistro.empty()) {
        error = "no hay carpeta de registro (FUNSHI_HOME)";
        return false;
    }
    FunshiRed::DireccionUdp loopback;
    if (!FunshiRed::DireccionUdp::desdeTexto("127.0.0.1", 1, loopback) ||
        !socket_.abrirServidor(0, loopback.ipRed)) {
        error = "no se pudo abrir el socket local del canal de control";
        return false;
    }
    token_ = generarToken();
    nlohmann::json j;
    j["tool"] = "engine-control";
    j["protocol"] = kVersionProtocolo;
    j["host"] = "127.0.0.1";
    j["port"] = socket_.puertoLocal();
    j["token"] = token_;
    j["pid"] = idProceso();
    j["version"] = versionMotor;
    if (!escribirRegistro(archivoRegistro, j, error)) {
        socket_.cerrar();
        token_.clear();
        return false;
    }
    archivoRegistro_ = archivoRegistro;
    return true;
}

void PuenteControlEditor::borrarRegistro() {
    if (archivoRegistro_.empty()) return;
    // Solo se borra si sigue siendo el de este proceso (otro editor pudo
    // publicar el suyo despues).
    std::ifstream entrada(archivoRegistro_);
    const nlohmann::json j = nlohmann::json::parse(entrada, nullptr, false);
    entrada.close();
    if (!j.is_discarded() && j.is_object() && j.value("token", std::string()) == token_) {
        std::error_code ec;
        fs::remove(archivoRegistro_, ec);
    }
    archivoRegistro_.clear();
}

void PuenteControlEditor::cerrar() {
    if (!socket_.abierto() && archivoRegistro_.empty()) return;
    // Los pedidos que quedaron esperando reciben un error en vez de esperar
    // hasta el timeout.
    for (const Captura& c : capturas_)
        enviar(c.destino.direccion,
               respuestaError(c.destino.id, "editor_closing", "el editor se esta cerrando"));
    if (hayAvance_)
        enviar(avance_.direccion,
               respuestaError(avance_.id, "editor_closing", "el editor se esta cerrando"));
    capturas_.clear();
    hayAvance_ = false;
    borrarRegistro();
    socket_.cerrar();
    token_.clear();
}

void PuenteControlEditor::enviar(const FunshiRed::DireccionUdp& destino,
                                 const std::string& texto) const {
    if (!socket_.abierto()) return;
    if (texto.size() > static_cast<std::size_t>(kTamanoMaximoMensaje)) {
        // Solo puede pasar con una consola muy larga: se avisa en vez de
        // mandar un datagrama que el sistema descartaria.
        const std::string aviso = respuestaError(
            "", "response_too_large", "la respuesta no entra en un datagrama; pedir menos lineas");
        socket_.enviar(destino, aviso.data(), static_cast<int>(aviso.size()));
        return;
    }
    socket_.enviar(destino, texto.data(), static_cast<int>(texto.size()));
}

void PuenteControlEditor::alComenzarCuadro() {
    acciones_.alComenzarCuadro();
    if (!socket_.abierto()) return;
    for (int i = 0; i < kPedidosPorCuadro; ++i) {
        FunshiRed::DireccionUdp origen;
        const int leidos = socket_.recibir(origen, buffer_.data(), static_cast<int>(buffer_.size()));
        if (leidos <= 0) break;
        atender(std::string(buffer_.data(), static_cast<std::size_t>(leidos)), origen);
    }
}

void PuenteControlEditor::atender(const std::string& texto,
                                  const FunshiRed::DireccionUdp& origen) {
    Pedido pedido;
    std::string codigo, mensaje;
    if (!interpretarPedido(texto, token_, pedido, codigo, mensaje)) {
        // Sin token valido no se contesta nada: el canal no se presenta a
        // quien no lo conoce.
        if (codigo != "unauthorized") enviar(origen, respuestaError(pedido.id, codigo, mensaje));
        return;
    }
    if (pedido.comando == "screenshot") {
        const auto ruta = pedido.args.find("path");
        if (ruta == pedido.args.end() || !ruta->is_string() ||
            !fs::path(ruta->get<std::string>()).is_absolute()) {
            enviar(origen, respuestaError(pedido.id, "invalid_args",
                                          "path tiene que ser una ruta absoluta al .png"));
            return;
        }
        capturas_.push_back({{origen, pedido.id}, ruta->get<std::string>()});
        return;
    }
    nlohmann::json resultado;
    const auto r = acciones_.ejecutar(pedido, resultado, codigo, mensaje);
    if (r == AccionesControlEditor::Resultado::Diferido) {
        hayAvance_ = true;
        avance_ = {origen, pedido.id};
        return;
    }
    enviar(origen, r == AccionesControlEditor::Resultado::Listo
                       ? respuestaOk(pedido.id, resultado)
                       : respuestaError(pedido.id, codigo, mensaje));
}

void PuenteControlEditor::alTerminarCuadro(const LectorVentana& leerVentana) {
    if (!capturas_.empty()) {
        int ancho = 0, alto = 0;
        std::vector<unsigned char> rgba;
        const bool leida = leerVentana && leerVentana(ancho, alto, rgba) && ancho > 0 &&
                           alto > 0 &&
                           rgba.size() >= static_cast<std::size_t>(ancho) * alto * 4;
        for (const Captura& c : capturas_) {
            std::string error;
            if (!leida) {
                enviar(c.destino.direccion,
                       respuestaError(c.destino.id, "capture_failed",
                                      "no se pudo leer la ventana del editor"));
            } else if (!guardarPng(c.ruta, ancho, alto, rgba, error)) {
                enviar(c.destino.direccion,
                       respuestaError(c.destino.id, "capture_failed", error));
            } else {
                nlohmann::json resultado = acciones_.resumenEstado();
                resultado["path"] = c.ruta;
                resultado["width"] = ancho;
                resultado["height"] = alto;
                enviar(c.destino.direccion, respuestaOk(c.destino.id, resultado));
            }
        }
        capturas_.clear();
    }
    bool ok = false;
    nlohmann::json resultado;
    std::string codigo, mensaje;
    if (acciones_.alTerminarCuadro(ok, resultado, codigo, mensaje) && hayAvance_) {
        enviar(avance_.direccion, ok ? respuestaOk(avance_.id, resultado)
                                     : respuestaError(avance_.id, codigo, mensaje));
        hayAvance_ = false;
    }
}

bool PuenteControlEditor::guardarPng(const std::string& ruta, int ancho, int alto,
                                     const std::vector<unsigned char>& rgba, std::string& error) {
    error.clear();
    if (ancho <= 0 || alto <= 0 || rgba.size() < static_cast<std::size_t>(ancho) * alto * 4) {
        error = "imagen vacia";
        return false;
    }
    std::size_t tam = 0;
    // flip = MZ_TRUE: la fila 0 de GL es la de abajo.
    void* png = tdefl_write_image_to_png_file_in_memory_ex(rgba.data(), ancho, alto, 4, &tam, 6,
                                                           MZ_TRUE);
    if (!png || tam == 0) {
        if (png) mz_free(png);
        error = "no se pudo codificar el PNG";
        return false;
    }
    std::error_code ec;
    const fs::path destino(ruta);
    if (destino.has_parent_path()) fs::create_directories(destino.parent_path(), ec);
    std::ofstream salida(destino, std::ios::binary | std::ios::trunc);
    if (salida) salida.write(static_cast<const char*>(png), static_cast<std::streamsize>(tam));
    const bool ok = static_cast<bool>(salida);
    mz_free(png);
    if (!ok) error = "no se pudo escribir " + ruta;
    return ok;
}

}  // namespace ControlEditor
