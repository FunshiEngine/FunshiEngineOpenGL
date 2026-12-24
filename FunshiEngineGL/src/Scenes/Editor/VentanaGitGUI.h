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
#ifndef VENTANA_GIT_GUI_H
#define VENTANA_GIT_GUI_H

#include <functional>
#include <string>

#include "../../ControlVersiones/ServicioGit.h"

// Ventana "Git del proyecto": activar git, guardar versiones, conectar con
// GitHub, subir, traer e historial. Git corre en un hilo aparte
// (ServicioGit); la ventana solo pinta lo ultimo que se leyo.
class VentanaGit {
public:
    // Carpeta y nombre del proyecto abierto (el nombre sirve de nombre del
    // repositorio en GitHub).
    void fijarProyecto(const std::string& carpeta, const std::string& nombre);
    // Guarda la escena y el proyecto (lo mismo que Ctrl+S) antes de una
    // version.
    void fijarGuardarProyecto(std::function<void()> guardar) { guardar_ = std::move(guardar); }

    // `jugando`: con el juego corriendo en el editor no se guarda ni se trae
    // nada (se guardaria el estado de la simulacion).
    void dibujar(bool& abierta, bool jugando,
                 const std::function<void(const std::string&)>& mostrarMensaje);

private:
    ControlVersiones::ServicioGit servicio_;
    std::function<void()> guardar_;
    std::string nombre_;
    bool pedidoInicial_ = false;
    unsigned vistas_ = 0;
    char mensaje_[256] = {};
    char url_[512] = {};
    char autorNombre_[128] = {};
    char autorCorreo_[128] = {};
    bool privado_ = true;
};

#endif // VENTANA_GIT_GUI_H
