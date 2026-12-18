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
#ifndef CAMARAEDICION_H
#define CAMARAEDICION_H

// Estado persistido por proyecto de la camara libre del viewport del editor.
// Vive en Memory/ConfiguracionProyecto.json y es completamente independiente
// de los objetos de la escena (Scene.db): mover la vista del editor nunca
// modifica ni marca como sucia la escena del juego.
struct CamaraEdicion {
    bool configurada = false;
    float posicion[3] = {0.0f, 0.0f, 0.0f};
    float rotacion[4] = {0.0f, 0.0f, 1.0f, 0.0f};
    float fov = 45.0f;
    float orthoSize = 5.0f;
    int proyeccion = 0;

    bool operator==(const CamaraEdicion& o) const noexcept {
        return configurada == o.configurada &&
               posicion[0] == o.posicion[0] &&
               posicion[1] == o.posicion[1] &&
               posicion[2] == o.posicion[2] &&
               rotacion[0] == o.rotacion[0] &&
               rotacion[1] == o.rotacion[1] &&
               rotacion[2] == o.rotacion[2] &&
               rotacion[3] == o.rotacion[3] &&
               fov == o.fov && orthoSize == o.orthoSize &&
               proyeccion == o.proyeccion;
    }
    bool operator!=(const CamaraEdicion& o) const noexcept {
        return !(*this == o);
    }
};

// Estado del editor que es propio de cada escena del proyecto: la camara
// activa elegida con "Usar" y la camara libre del viewport.
struct EstadoEscenaEditor {
    int camaraActivaId = -1;
    CamaraEdicion camaraEdicion;

    bool operator==(const EstadoEscenaEditor& o) const noexcept {
        return camaraActivaId == o.camaraActivaId &&
               camaraEdicion == o.camaraEdicion;
    }
    bool operator!=(const EstadoEscenaEditor& o) const noexcept {
        return !(*this == o);
    }
};

#endif // CAMARAEDICION_H
