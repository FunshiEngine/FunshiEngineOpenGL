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
#ifndef CAPAS_TERRENO_COMANDO_H
#define CAPAS_TERRENO_COMANDO_H

#include <string>

#include "../IComando.h"
#include "../../Objetos/Componentes/Terreno/Terreno.h"

class SceneRegistry;

// Agregar o quitar una capa de pintura del terreno como una entrada del
// historial. Guarda las capas de antes y de despues y, si el cambio movio los
// canales del splatmap, tambien la pintura. Como el pincel, se crea despues
// de hacer el cambio: la primera ejecucion no hace nada.
class CapasTerrenoComando : public IComando {
public:
    CapasTerrenoComando(SceneRegistry* escena, int idObjeto, EstadoCapasTerreno antes,
                        EstadoCapasTerreno despues, std::string descripcion);

    void ejecutar() override;
    void deshacer() override;
    std::string descripcion() const override { return descripcion_; }

private:
    Terreno* terreno() const;

    SceneRegistry* escena_ = nullptr;
    int idObjeto_ = -1;
    EstadoCapasTerreno antes_;
    EstadoCapasTerreno despues_;
    std::string descripcion_;
    bool yaAplicado_ = true;
};

#endif  // CAPAS_TERRENO_COMANDO_H
