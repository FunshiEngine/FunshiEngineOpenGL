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
#ifndef OBJETOS_SOCKETHUESO_H
#define OBJETOS_SOCKETHUESO_H

#include <string>

#include "../Nucleo/Component.h"

// Adjunta la transformacion global de este objeto a un hueso concreto del
// AnimadorEsqueletico de su padre (ej. "mano_der", "cabeza"). El Transform
// local del objeto funciona como offset respecto al hueso.
class SocketHueso : public Component {
public:
    SocketHueso() = default;

    const std::string& nombreHueso() const noexcept { return nombreHueso_; }
    void setNombreHueso(const std::string& nombre) { nombreHueso_ = nombre; }

    bool activo() const noexcept { return activo_; }
    void setActivo(bool activo) noexcept { activo_ = activo; }

protected:
    void serializeComponent(std::ofstream* file) override;
    void deserializeComponent(std::ifstream* file) override;

private:
    std::string nombreHueso_;
    bool activo_ = true;
};

#endif  // OBJETOS_SOCKETHUESO_H
