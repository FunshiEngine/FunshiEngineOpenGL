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
#ifndef PORTAPAPELES_COMPONENTE_H
#define PORTAPAPELES_COMPONENTE_H

#include <memory>
#include <string>
#include <vector>

class Component;
class GameObject;

// Portapapeles en memoria para copiar y pegar componentes entre objetos (o
// escenas) sin retener punteros crudos al componente de origen.
class PortapapelesComponente {
public:
    static PortapapelesComponente& instancia();

    // Captura un snapshot binario de `componente` y recuerda su tipo canonico.
    bool copiar(Component& componente);
    bool tieneDatos() const noexcept { return !tipo_.empty() && !bytes_.empty(); }
    const std::string& tipo() const noexcept { return tipo_; }
    const std::vector<char>& bytes() const noexcept { return bytes_; }
    void limpiar();

    // Utilidades reutilizables para undo/redo de "Pegar valores".
    static bool capturarBytes(Component& componente, std::vector<char>& salida);
    static bool aplicarBytes(Component& componente, GameObject& destino,
                             const std::vector<char>& datos);

    // true si el objeto destino puede recibir una nueva instancia del
    // componente copiado (respeta unicidad, soloRaiz y prerequisitos).
    bool puedePegarComoNuevo(const GameObject& destino) const;
    // true si `destinoComp` es del mismo tipo que el componente copiado.
    bool coincideTipo(const Component& destinoComp) const;

    // Crea un componente nuevo inicializado con los bytes copiados (nullptr si
    // no cumple unicidad/requisitos o falla la deserializacion).
    std::unique_ptr<Component> crearCopiaPara(GameObject& destino) const;
    // Sobrescribe las propiedades de `destinoComp` con los bytes copiados.
    bool pegarValoresEn(Component& destinoComp, GameObject& destinoObj) const;

private:
    std::string tipo_;
    std::vector<char> bytes_;
};

#endif // PORTAPAPELES_COMPONENTE_H
