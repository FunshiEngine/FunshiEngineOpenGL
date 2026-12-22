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
#ifndef FUNSHI_CONTROL_PUENTE_CONTROL_EDITOR_H
#define FUNSHI_CONTROL_PUENTE_CONTROL_EDITOR_H

// Canal de control del editor para herramientas locales (FunshiCLI): un socket
// UDP en 127.0.0.1 con puerto elegido por el sistema y un token al azar. El
// puerto y el token se publican en <FUNSHI_HOME>/registry/engine-control.json
// (solo legible por el usuario), que se borra al cerrar.
//
// Todo corre en el hilo principal: alComenzarCuadro() lee y atiende los
// pedidos antes de actualizar la escena, y alTerminarCuadro() (antes del swap)
// toma las capturas pendientes y contesta los avances de cuadros que
// terminaron. Sin pedidos, el costo es una lectura no bloqueante por cuadro.
//
// Ademas de los comandos de AccionesControlEditor atiende:
//   screenshot {path}   PNG de la ventana tal como se ve (ruta absoluta)

#include "../Red/SocketUdp.h"
#include "AccionesControlEditor.h"

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace ControlEditor {

class PuenteControlEditor {
public:
    // Lee la ventana en RGBA8, con la fila 0 abajo (como glReadPixels).
    using LectorVentana =
        std::function<bool(int& ancho, int& alto, std::vector<unsigned char>& rgba)>;

    explicit PuenteControlEditor(AccionesControlEditor& acciones);
    ~PuenteControlEditor();

    PuenteControlEditor(const PuenteControlEditor&) = delete;
    PuenteControlEditor& operator=(const PuenteControlEditor&) = delete;

    // Abre el socket y publica el registro. false con el motivo en `error`.
    bool abrir(const std::string& archivoRegistro, const std::string& versionMotor,
               std::string& error);
    void cerrar();

    bool abierto() const noexcept { return socket_.abierto(); }
    std::uint16_t puerto() const noexcept { return socket_.puertoLocal(); }
    const std::string& token() const noexcept { return token_; }
    const std::string& archivoRegistro() const noexcept { return archivoRegistro_; }

    void alComenzarCuadro();
    void alTerminarCuadro(const LectorVentana& leerVentana);

    // Guarda pixels RGBA8 con la fila 0 abajo como PNG (derecho).
    static bool guardarPng(const std::string& ruta, int ancho, int alto,
                           const std::vector<unsigned char>& rgba, std::string& error);

private:
    struct Destino {
        FunshiRed::DireccionUdp direccion;
        std::string id;
    };
    struct Captura {
        Destino destino;
        std::string ruta;
    };

    AccionesControlEditor& acciones_;
    FunshiRed::SocketUdp socket_;
    std::string token_;
    std::string archivoRegistro_;
    std::vector<Captura> capturas_;
    bool hayAvance_ = false;
    Destino avance_;
    std::vector<char> buffer_;

    void atender(const std::string& texto, const FunshiRed::DireccionUdp& origen);
    void enviar(const FunshiRed::DireccionUdp& destino, const std::string& texto) const;
    void borrarRegistro();
};

}  // namespace ControlEditor

#endif  // FUNSHI_CONTROL_PUENTE_CONTROL_EDITOR_H
