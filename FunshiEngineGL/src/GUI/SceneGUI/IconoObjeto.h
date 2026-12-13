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
#ifndef GUI_SCENEGUI_ICONO_OBJETO_H
#define GUI_SCENEGUI_ICONO_OBJETO_H

// Cada fila de la Jerarquia lleva el icono del componente que mejor dice que
// es el objeto: una camara, una luz, un modelo... Si no tiene ninguno de esos,
// va el icono de objeto vacio. Solo trabaja con nombres de tipo, asi se prueba
// sin escena.

#include <string>

namespace IconoObjeto {

// Tipos que dan su icono al objeto, del mas representativo al menos. Un
// objeto con camara y script se ve como camara.
inline const char* const* tiposRepresentativos(int* cantidad) {
    static const char* const tipos[] = {
        "CameraComponent", "Light",          "Model",          "SpriteRenderer",
        "Terreno",         "Tilemap",        "EmisorParticulas", "AudioSource",
        "Musica",          "Skybox",         "InterfazGrafica", "InterfaceComponent",
        "UIComponent",     "RigidBody",      "Script",
    };
    if (cantidad) *cantidad = static_cast<int>(sizeof(tipos) / sizeof(tipos[0]));
    return tipos;
}

// Devuelve el tipo de componente cuyo icono lleva el objeto, o "" si no tiene
// ninguno de la lista. tiene(tipo) dice si el objeto tiene ese componente.
template <typename Tiene>
std::string tipoParaIcono(Tiene&& tiene) {
    int cantidad = 0;
    const char* const* tipos = tiposRepresentativos(&cantidad);
    for (int i = 0; i < cantidad; ++i)
        if (tiene(std::string(tipos[i]))) return tipos[i];
    return std::string();
}

}  // namespace IconoObjeto

#endif
