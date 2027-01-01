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
#ifndef FIRMACLAVES_H
#define FIRMACLAVES_H

#include <cstddef>
#include <string>
#include <vector>

// Secuencia de claves con la que se armo por ultima vez un mapa de estados
// (el de las ventanas del menu). Se recorre la secuencia del cuadro con
// comenzar, agregar y terminar: si es la misma que la guardada, el mapa ya
// tiene exactamente esas claves y alcanza con actualizar sus valores; si no,
// hay que rearmarlo. La secuencia nueva queda guardada reutilizando las
// cadenas, asi que una secuencia igual no asigna memoria.
class FirmaClaves {
public:
    void comenzar() noexcept {
        usadas_ = 0;
        igual_ = true;
    }

    // Agrega la clave siguiente. Devuelve true si la secuencia sigue siendo
    // igual a la guardada hasta esta clave inclusive.
    bool agregar(const std::string& clave) {
        if (igual_ && usadas_ < claves_.size() && claves_[usadas_] == clave) {
            ++usadas_;
            return true;
        }
        igual_ = false;
        if (usadas_ < claves_.size()) claves_[usadas_].assign(clave);
        else claves_.push_back(clave);
        ++usadas_;
        return false;
    }

    // true si la secuencia completa es igual a la guardada; la del cuadro
    // queda guardada para la proxima comparacion.
    bool terminar() {
        const bool igual = igual_ && usadas_ == claves_.size();
        if (usadas_ < claves_.size()) claves_.resize(usadas_);
        return igual;
    }

    // Olvida la secuencia guardada: la proxima nunca es igual.
    void olvidar() noexcept { claves_.clear(); }

private:
    std::vector<std::string> claves_;
    std::size_t usadas_ = 0;
    bool igual_ = true;
};

#endif
