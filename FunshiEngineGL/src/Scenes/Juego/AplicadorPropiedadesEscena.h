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
#ifndef APLICADOR_PROPIEDADES_ESCENA_H
#define APLICADOR_PROPIEDADES_ESCENA_H

#include "../../Configuracion/Apariencia.h"
#include "../../Configuracion/DimensionProyecto.h"

class LightSystem;
class PhysicsEngine;
class PropiedadesEscena;
class SceneRegistry;

// Resuelve y sincroniza las propiedades globales de la escena raiz
// (color de fondo 2D, luz ambiente y gravedad fisica) evitando sobrescribir
// cambios hechos por scripts en fisica mientras la gravedad de escena no varie.
class AplicadorPropiedadesEscena {
private:
    const PhysicsEngine* fisicaSincronizada_ = nullptr;
    const PropiedadesEscena* propiedadesSincronizadas_ = nullptr;
    float gravedadAplicada_[3] = {0.0f, 0.0f, 0.0f};

public:
    PropiedadesEscena* propiedades(SceneRegistry* registry) const;
    void colorFondo(SceneRegistry* registry, DimensionProyecto dimension,
                    const Apariencia& apariencia, float out[3]) const;
    void aplicar(SceneRegistry* registry, LightSystem& lightSystem,
                 PhysicsEngine* physics);
    void reiniciarCache() noexcept;
};

#endif // APLICADOR_PROPIEDADES_ESCENA_H
